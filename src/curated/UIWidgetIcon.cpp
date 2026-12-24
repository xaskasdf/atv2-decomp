/* UIWidgetIcon - 30 funcs (ubes-widget (spin) + formulate-fade + ContainerQueue-text)
 * globals: iRam00489038 (ctxt) iRam00488f38 (time-cfg) fRam0048a1e0-6c (scale)
 *     iRam004a7b08 (global-count) fRam0048a7b08
 * vtables: 0x458cb0 (icon-a) 0x4585f0 (icon-b) 0x458530 (widget-b) 0x45d550 (text)
 * mem-tags: 0x436c30 (text-swap) 0x42e090-0x0 (xml)
 */

/* ============ A: UIWidgets (0x002350d0..0x002351b0) ============ */
/* 002350d0 (112B) check-show-bits (f+0x38 = 0; if f+0x44 == 0 or f+0x48 == 0:
     vptr-0x24/0x1c CALL (icon-or-both)) */
void WidgetsCheckShow_002350d0(UIWidgets *self) { /* check-show-bits */ }
void WidgetsUnsetC_00235140(int self) { /* unset-c (f+0x4c = 0) */ }
void WidgetsSetC_00235150(int self) { /* set-c (f+0x4c = 1) */ }
void WidgetsUnsetB_00235160(QuadzillaUIWidgets *self) { /* unset-b (f+0x38 = 0) */ }
void WidgetsShowBits_00235170(int self) { /* show-bits (vptr-0x24 CALL; jump-table) */ }
void WidgetsNoop_00235180(void) { /* noop */ }
/* 00235190 (28B) set-flag-check (f+0x38 = arg2 == 0 ? 0 : 1) */
void WidgetsSetFlagCheck_00235190(int self, long p2) { /* set-flag-check */ }
/* 002351b0 (148B) ube-ctor (FUN-00234ed0; vtable 0x458cb0; VU0-zero f+0x70-0x90;
   f+0x70-0x7c / 0x8c / 0x9c / 0xb0 / 0xa4 / 0xa0 / 0x7c / 0x8c / 0x9c = 0x3f800000
     (4-eq)); rest-of-0x7c/0x84/0x88/0x8c/0x90/0x94/0x98 = 0) */
u64 WidgetsUbeCtor_002351b0(u64 self) { /* ube-ctor */ }

/* ============ B: icon-b 0x00239a90..0x0023a9c0 ============ */
/* 00239a90 (76B) icon-ctor (FUN-00234ed0 (this); vtable 0x4585f0; FUN-002b47f0
   (this+0x68/0xb4) init) */
int IconWidgetCtor_00239a90(UIWidgetIcon *self) { /* icon-ctor */ }
/* 00239ae0 (124B) icon-dtor (FUN-002b48b0 (idx-0xb4/0x68, -1); FUN-00234f50 (0);
   FUN-00103e70) */
long IconWidgetDtor_00239ae0(UIWidgetIcon *self, short p2) { /* icon-dtor */ }
/* 00239b60 (2132B) icon-init-xml (FUN-00234fb0 (this); FUN-00142150 (0x42e090->
     0x42e4d0, str); FUN-0036f788 str-manip; FUN-PSXScreenObjects-internal-002b4920
   (this+f+0x68, str, 0); FUN_00142460 (0x42e540/0x42e560/0x42e570/0x42e590) per-
   -matrix (f-0x84-0x90 x-y-width-height f-0xa8-bit0); FUN_00142150 (str-0x42e570/
     0x42e590) - FUN-00142150 (f-0x68-0x6c-0x70-0x74 x-y-w-h); FUN_001421b0 (f-0x98
     -f-0x9c-f-0xa0; FUN-00142150 (f-0x78-0x7c (4-byte-bp32-rune); FUN-00141ca0
   (f-0xa64-of-tbn) - FUN-00141ca0 (f-0x42e600/0x470-tbn (f-0x1b8-0x1c0-f-0xd0-0x
     200 - f-0x78-0x7c)))
   FUN-PSXScreenObjects-internal-002b4920 (x2 A + B))) */
void IconInitXml_00239b60(u64 self, u64 p2, u64 xml) { /* icon-init-xml */ }
/* 0023a3d0 (76B) icon-draw (if f+0x38 == 0: FUN-002b4bd0 (f+0xb4) else FUN-002b4bd0
     (f+0x68); FUN-00106370) */
void IconDraw_0023a3d0(u64 self) { /* icon-draw */ }
/* 0023a450 (280B) widget-ctor (FUN-00234ed0; vtable 0x458530; clear f+0x70-0x88-f-
     0x98-f-0x9c-f-0xa8-f-0x1e4-0x1fc-f-0x240-f-0x248-f-0x250-f-0x254-f-0x1c8-f-
     -0x1dc; VU0-zero (f-0x74-0x84-f-0xc0-0xd0; 0x3f800000-f-0x7c-f-0xa8-f-0x250-
     0x3f800000-f-0x160-0x40c90fdb); iRam004a7b08++) */
u64 WidgetCtor_0023a450(u64 self) { /* widget-ctor */ }
/* 0023a570 (152B) widget-dtor (vtable 0x458530; iRam004a7b08--; if < 1: FUN_
     -0023b310; f-0xb4-f-0xb8 = 0; FUN-00234f50; FUN-00103e70) */
long WidgetDtor_0023a570(long self, short p2) { /* widget-dtor */ }
/* 0023a610 (44B) widget-draw (FUN-0023b130; FUN-00106b20 (param_1)) */
void WidgetDraw_0023a610(u64 self) { /* widget-draw */ }
/* 0023a640 (640B) widget-init-xml (FUN-00234fb0; f+0x244 = p2; FUN-001421b0 (f-0x9c
     -0x^.a-0xa44 (per-xml); FUN-00142200 (f-0x90-0x98); FUN-00142250 (0x42e048, f-
     -0x70) + FUN-00142200 (f-0x500) - FUN-00142250 (0x42e058, f-0xc0) + FUN-00142200
     (f-0x1f8-check (f+0x1f8)) f-0x42e068; FUN-001421b0 (0x42e720, f-0xb0);
     FUN-0023b200 (UIWidgets-internal); FUN-001421b0 (0x42e758, f-0x248) + FUN-0x
     -0021b0 (f-0x42e2f0-f-0x1ecc); FUN-00141ca0 (0x42e0c8, f-0xe0-0x184);
     FUN-0023afc0 (if f+0x248 == 0 - a-f-0x1e4)) */
void WidgetInitXml_0023a640(u64 self, u32 p2, u64 p3, u64 xml) { /* widget-init-xml */ }
/* 0023a8c0 (252B) setup-fun-set (f-0x34/0x244/0x9c/0xa0/0xa4/0xa8/0x90/0x94/0x98/
     -0x70-0x7c-0xc0-0xcc-d0-dc (param_4⚅) f-0xb0-f-0x248-f-0xac;
     FUN-0036fa00 (f-0x1a0-f-0xe0, str-f+0x5b); UIWidgets-internal-0023b200) */
void WidgetSetupFast_0023a8c0(u64 self, u32 p2, u32 p3, u32 *p4) { /* setup-fast */ }
/* 0023a9c0 (368B) widget-begin (if f+0x1e4 == 0: if f+0x240 > 0 (u32: timer-anim)
     - REG_RCNT0_COUNT (iRam-0x4a7b10 (f-0x260)); FUN-0023b130; Fun-00234fb0;
     FUN-0023b130; vptr-0x24 CALL; FUN-00235050)) */
void WidgetBegin_0023a9c0(u64 self) { /* widget-begin */ }
/* 0023ab30 (120B) widget-begin-toggle (if f+0x248 + f+0x1ec + f+0x1e4 all != 0:
     toggle f+0x1e4 (not); f+0xa8 = 1; vptr-0x1c CALL; FUN-002350d0)) */
void WidgetBeginToggle_0023ab30(u64 self) { /* widget-begin-toggle */ }
/* 0023abb0 (352B) widget-update-widgets (if f+0x1e8 == 0: FUN-00362de0 (clock-R
     of-iRam-0x88f38 (REG_RCNT0_COUNT; f-0x260)); FUN-003b2ba0 (diff / 1000) +
     FUN-003b4458 (ms); check (f-0x240-f-0x1a8-check FUN-0023afc0);
     FUN-0023ad10; FUN-001064b0) */
void WidgetUpdate_0023abb0(u32 p1, u64 self) { /* widget-update */ }
/* 0023ad10 (444B) widget-tracks-fun (if f+0xa8 == 0: FUN-0023aed0/0023af20/
     -0023af70 (spanners); if f+0x68 != 0: VU0-opecorp (fStack_50/0x40 stack (fStack_
     -0而已1bT36 (aStack_50/40. VU0-of-VU0-ops _lqc2 + _v-opmula + _vrsqrt; FUN-
     -00165c40 (f-0x68->f-0x70->f-0x02 (f-0x-f-0x4); set f-0!!)))
     (f-0x68 (f-0x-f-f)))
void WidgetTracksFun_0023ad10_Find - /* widget-tracks-alloc */
void WidgetTracksFun_0023ad10(u32 p1, u64 self) { /* widget-tracks-fun */ }
/* 0023aed0/a0023af20 (80B x2 curves-anim-play (FUN-00165fc0 (f-0x600-a-arr; f-
     -0x90-f-0x94-f-0x98) with 4-eq-0x3f800000-f-0x10 (f+0x10)) */
void WidgetsAnimPlay_0023aed0(float dt, int self) { /* anim-play-x */ }
void WidgetsAnimPlay_0023af20(float dt, int self) { /* anim-play-y */ }

/* ============ C: formulate-fade (0x002af060..0x002afb80) ============ */
/* 002af060 (484B) str-check (return 0x23/0x24/0x25/0x26/0x27-0x32 or -1 per
     FUN-0036f8b8 (str arg) - 0x436dc8-0x436ec0 (7-values)); */
u32 UbeStrCheck_002af060(u64 a, u64 str) { /* str-check */ }
/* 002af250 (280B) formulate-ctor (FUN-00234ed0; vtable 0x45d550; FUN_002b44b0 (f+
     -0x68); f-0x1a4-0x1a8-0-0x1a0-f-0x1a4 (per-1);
     f-0x1a8 = 0x3f800000; f-0x1ac = 0; f-0x1b4 = 0; f-0x1d0 = 1;
     f-0x178 = 0; f-0x1dc = 0x3f800000; f-0x188 = 0x3f800000;
     f-0x18c = 0; f-0x190 (0x190) = 0x40c90fdb; f-0x1a4 (0x1a4) = f-0x1ed-f-0x1c8 */
int FomulateCtor_002af250(UIWidgetIcon *self) { /* formulate-ctor */ }
/* 002af400 (960B) formulate-init-xml (FUN-00234fb0; FUN-00141ca0 (0x437058/0x437068);
   FUN-002af990 (formulate-str-check) per-FUN-00141ca0 (0x43705a-buf) -> f-0x1b8/
     0x1bc; FUN-001421b0 f-0x178-f-0x1a4-0x178-0x-f-0x198-f-0x172-0x-f-0x172-f-0-
     -0x78-0xf8; FUN-00142250 (0x436ca0); f-0x194 (some-arg-f-0x184-0x-f-0x14e-
     0x436ca0-0x436cc0-0x4f36cc0);
   switch (FUN-002af990-0x436cd0-0x436d00) - f-0x180 (0/1/2/3/4);
     FUN-00141ca0 (0x4370f8) 0x43480000-f-0x1c4-0x1c4-f-0x1c4;
     FUN-00141ca0 (f-0x437058) - 0x437058 (f-0x1d4-f-0x178-f-0x1-))  */
void FormulateInitXml_002af400(u64 self, u64 p2, u64 xml) { /* formulate-init-xml */ }
/* 002af7d0 (108B) formulate-draw (if f+0x190 != 0: FUN-002b01c0 (draw-all); if f-
     -0x188 == 0: if f-0x18c != 0: FUN-002afbf0 (i32; f-0x18c = 0;) else: FUN-
     002afec0 (formulate-entries); FUN-001062e0)) */
void FormulateDraw_002af7d0(u64 self) { /* formulate-draw */ }
/* 002af840 (224B) formulate-input-check (FUN-00141ca0 of DAT+0x04-0x-f-0x-f-0-0; -
     -0x1b8/0x1bc per-DAT-0x00404818->f+0xd20->+0x18-CALL (f-0x1b8/0x1bc, 2);
     VU0-check (f-0x188-0x18c (FUN-001064b0) - FUN-_));
   -param_2-load-per-f-0x2c4 (FUN-001064b0 (param_1, param_2)) */
void FormulateInputCheck_002af840(u32 p1, u64 self) { /* input-check */ }
/* 002af920 (112B) link-traverse-draw (FUN-00121cb0 (f-0x1b8/0x1bc, 2, p2, -1); FUN-
     -00106920)) */
void FormulateLinkTraverse_002af920(u64 self, u64 p2, u64 p3) { /* link-traverse */ }
/* 002af990 (484B) str-check-b (same str-0x23-0x32-check FUN-0036f8b8 (FUN-0x-
     -0x-0x-0x-0x)) */
void UbeStrCheck2_002af990(void) { /* str-check-b */ }
/* 002afb80 (100B) idx-check (FUN_002b44d0 (idx) + FUN-00106370 (f-0x18c)) */
void UbeIdxCheck_002afb80(void) { /* idx-check */ }

/* ============ D: ContainerQueuewidgets (0x002af370..0x002b01c0) ============ */
/* 002af370 (144B) widgets-dtor (vtable 0x45d550; FUN-00103df0 (f-0x1d4, 0x436c30,
     0x84e); FUN-002b44d0 (+0x68); FUN-00234f50 + FUN-00103e70) */
long WidgetsDtor_002af370(UIWidgetIcon *self, short p2) { /* widgets-dtor */ }
/* 002afbf0 (716B) widgets-take-up-text (if f-0x1d4 != 0 and f-0x1d4 != arg; fun-drop
     pop via FUN-002b4510 + FUN-00189c50 + FUN-00189e00 (f-0x1a0) + ContainerQueue-
     internal-002b45f0 (re-push); FUN-00189c30 + FUN-0036fb98 (f-0x1e0 - str-len);
     FUN-00106050 + vptr-CALL-0x10 (child);
     line-break-selection via FUN-002afb80 (check idx so idx-of-f-0x1d4-str) -
     -FUN-00189e00 (f-0x-f-FUN-001043e70; text-layout-walk checks (f-0x-f-0-
   FUN-00103e30 (400, 0x436c30, 0x9cd) + FUN-00188ea0 (str) - TextOverlay-
     internal-001890a0 (child, str) - FUN-00189bf0/00189e70/00189f30/00189de0/
     00189cc0/00189e00/00189cf0 (moreoves))) */
void WidgetsTakeUpText_002afbf0(u64 self) { /* take-up-text */ }
/* 002afec0 (756B) widgets-take-up-text-b (same shape but for bottom-formulate (f-
     -0x-0x; ContainerQueue-internal-002b4680 via FUN-002b4580 (pop-of-
     f-0x1d8-listen)) */
void WidgetsTakeUpTextB_002afec0(u64 self) { /* take-up-text-b */ }
/* 002b01c0 (984B) widgets-build-text (f-0x1d4-text-layout (FUN-0036fb98) - walk-by-
   word (f-0x178 rows) - FUN-00103c20 (0x436c30); FUN-00189c50 (f-0x1a0-f-0x-
     -0x178-0x-0x1a4-0x1a8-0x436c30-f-0x-0-read-draw-walk-Container; fun-psx-
   tab-layout-ContainerQueue-internal-002b4680) (*param_1-child+0x-0x)) */
void WidgetsBuildText_002b01c0(u64 self) { /* build-text */ }

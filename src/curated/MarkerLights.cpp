/* MarkerLights - 30 funcs (marker-slot broadcast + light-row sliders)
 * globals: iRam00489038 (game-vec ctx) DAT_00404818 (cfg: +0x298/0x29c + +0x2c4-f0-
     -0x36-0x50 (+0x2a4-config-tbl); DAT_00404820 (table) fRam004a9510/0x14/0x18/
   0x1c (local-xform mtx) uRam00462d40/0x462d50 - aural-obj; cRam004610c8-0xd4)
 * vtables: 0x45f200 (stunt-text) 0x45f180 (morph-mtx) 0x45f100 (text-widget)
 *     0x45ea90/0x45ea98 (aru) 0x45ea10 (particles) 0x45ee60/0x45ee68 (render-
 *     -array)
 * mem-tags: 0x43ba40 (slot-list) 0x42ec60 0x428d60 0x436c30 (aurs-tabl) 0x43adf0
 */

/* ==== 1: ContainerList-slot (0x002eb390).. ==== */
/* 002eb390 (124B) slot-init (FUN-00103ee0 (param_2<<2, 0x43ba40, 0x41); f+0x8 =
     arr; f+0xc = param_3; f+0x10 = param_2; bit0 |= 1) */
u32 SlotInit_002eb390(int self, int p2, u32 p3) { /* slot-init */ }
/* 002e1430 (236B) marker-check-time (FUN-002b4ee0 (walk f-0x3c->+0x8-arr (f-0x-
     +0x8 count). if f-0x1c < 10.0: f-0x1c = 0x41200000; f-0x20 = 0x41200000-if-get-
     (f-0x1c < f-0x20); FUN-00106240)) */
void MarkerCheckTime_002e1430(u64 self) { /* marker-check-time */ }
/* 002e15a0 (260B) marker-draw-fun (FUN-002b4bd0 per-slot (f-0x3c->+0xc-0x3c-f-0-
     -arr count) - walk f-0x3c->f-0x14-arr (f-0x-0x14-count) via vptr+CBB8-of-12;
     FUN-00106370 (if bit0-not-of-f-0x4c) */
void MarkerDraw_002e15a0(u64 self) { /* marker-draw */ }
/* 002e16b0 (188B) marker-position-set (f-0x30/0x34 = p2/p3; walk f-0x3c-arr (FUN-
     _002e0250 (idx, x, y)) and FUN-002e00c0 (idx, x, y) on second array) */
void MarkerPosSet_002e16b0(int self, u32 p2, u32 p3) { /* pos-set */ }
/* 002e1770 (132B) marker-on-off-fun (walk f-0x3c->f-0x14-arr (f-0x-0x14-count) via
     reset-off (if f+0x4 != 0: vptr-0x2c-0x8 CALL (child, 0))) */
void MarkerOffFun_002e1770(int self) { /* marker-off-fun */ }
/* 002e1800 (76B) stunt-text-ctor (FUN-002e0480; vtable 0x45f200; default-f-0x50/0x54 
     (0xbf800000) - f-0x5c = 0; f-0x58 = 1) */
u64 StuntTextCtor_002e1800(QuadzillaStuntText *self) { /* stunt-text-ctor */ }
/* 002e1850 (96B) stunt-text-dtor (vtable 0x45f200; FUN-002e0500 (self, 0);
     FUN-00103e70) */
long StuntTextDtor_002e1850(long self, short p2) { /* stunt-text-dtor */ }
/* 002e18b0 (672B) stunt-text-init-xml (FUN-001a98a0 (vec); if f-0x44 == -1: = 0;
     FUN-002e06c0 (self, p2, p3, p4); FUN-00141810 (p2, p3); walk f-0x3c->f-0x14-arr
     (count): FUN_001039d0 (0x43afb8, idx) + FUN-001421b0 / FUN_001039d0 (0x43afe0,
     idx) + FUN-00142150 (via 0x43a598); check (via idx-vs-0x43a598)
     if f+0x48 == 6 && DAT+0x298->+0x0 == 2: swap x2 (via -0x3c->f+0x4-field-1-vs-
   -0x3c->f+0xc-field-1-so-f-0x--0x-0x-f-0x-0x-swap (if swap-w identifying gl
               f-0x3c->f-0x14-f-0x-f-0x-0x-)) */
void StuntTextInitXml_002e18b0(u64 self, u64 p2, u64 p3, u64 p4) { /* stunt-text-init-xml */ }
/* 002e1b50 (244B) stunt-text-fun (f-0x58 = p3; f-0x50 = p1; per-walk f-0x3c-arr (f-
     -0x-0x-i-f-0x18 = (idx-f+0x14 / f-0x50) * per-mode (0/1 - per f-0x58);
     walk f-0x3c->f-0x14 (f-0x-0x-idx-f+0x28 = (idx-f+0x24 / f-0x54) * per-mode)) */
void StuntTextFun_002e1b50(float p1, int self, u32 p3) { /* stunt-text-fun */ }
/* 002e1c50 (24B) stunt-text-reset (f-0x50/0x54 = 0xbf800000; f-0x5c = 1) */
void StuntTextReset_002e1c50(int self) { /* stunt-text-reset */ }
/* 002e1c70 (60B) stunt-text-tick (if f-0x50 > 0: f-0x50 -= p1; if <= 0: f-0x50 = 0;
     FUN-001064b0) */
void StuntTextTick_002e1c70(float p1, int self) { /* stunt-text-tick */ }
/* 002e1cb0 (676B) stunt-text-tick-markers (f-0x5c (bit-check) - update via 0x54/0-
     -0x50-delta (f-0x58-0-nop (per-f-0x3c->f-0x-f-0x10 (f+0x14)); 0x-f-0x-f^0--0
     (f+0x-a-f-0); if p1 == 0: f-0x50/0x54 = 0xbf800000)) */
void StuntTextTickMk_002e1cb0(u64 self) { /* tick-markers */ }

/* ==== 2: morph-mtx widget (0x002e1f60..0x002e9c90) ==== */
/* 002e1f60 (108B) morph-mtx-ctor (FUN-002e0480; vtable 0x45f180; VU0-zero-f-0x70; f-
     -0x50-0x5c (0xffffffff - per-defaults); f-0x60 = 0; copy-mtx (fRam004a9510-
     0x1c to f-0x70-0x7c); f-0x80 = 0; f-0x84 = 0xff) */
u64 MorphMtxCtor_002e1f60(u64 self) { /* morph-mtx-ctor */ }
/* 002e1fd0 (96B) morph-mtx-dtor (vtable 0x45f180; FUN-002e0500 (self, 0);
     FUN-00103e70) */
long MorphMtxDtor_002e1fd0(long self, short p2) { /* morph-mtx-dtor */ }
/* 002e2030 (548B) morph-mtx-init-xml (if f-0x44 == -1: = 1; FUN-002e06c0; walk f-
     -0x3c-arr (f-0x-0x+0x8-array count): FUN-0036fa00 (str-idx); FUN-0036f6b0
     (str-0x43aff0/0x43b010) per-f-0x50/0x54 (local-sift via marker-check - f-0x-
     -0x-0x-0x-text-xform);
     if f+0x3c->+0xc != 0: link-f-0x-f-0x-fun-f-0x---0xc8-f-0x-f-0); */
void MorphMtxInitXml_002e2030(u64 self) { /* morph-mtx-init-xml */ }
/* 002e2260 (44B) morph-mtx-tick (FUN-002e2290; FUN-002e1520 (param_1)) */
void MorphMtxTick_002e2260(u64 self) { /* morph-mtx-tick */ }
/* 002e2290 (796B) morph-mtx-fun-check (idx-of-mode-slt-via-DAT+0x29c->+0x40->+0x34
     @ f-0x38-idx; f-0x70/0x74/0x78/0x7c (via fRam004a9510/0x14/0x18); if f-0x-
     -0x178-+0x50 != 0: f-0x58-bits (via f-0x-0x-0x-a-class-check); cRam004-...
     f-0x-0x-0x-a-fun-idx-f-0x-0x-de - f+0x-0x-swap-x-index (0x42)) */
void MorphMtxFun_002e2290(int self) { /* morph-mtx-fun */ }
/* 002e25e0 (56B) reset-markers (f-0x3c->+0x10-0x50 / +0x54 / -0x58 = 0) */
void ResetMarkers_002e25e0(int self) { /* reset-markers */ }
/* 002e2620 (144B) text-widget-ctor (FUN-002e0480; vtable 0x45f100; f-0x50-0xa4 = 0; 
     f-0x64 = 0x3f800000) */
u64 WidgetLightCtor_002e2620(u64 self) { /* widget-light-ctor */ }
/* 002e26b0 (292B) text-widget-dtor (vtable 0x45f100; walk slot-0x-0x50 (fun-vptr-
     +0x8-0x8-idx) + slot-0x88 (fun-vptr-0x-0x-0x-0x-0x-fun-link-of-f-0x78 -
     CollisionObject-internal-0011eca0 (f+0x-f-0x-0x-4))) */
long WidgetLightDtor_002e26b0(long self, short p2) { /* widget-light-dtor */ }

/* ==== 3: marker-slot-block-check (0x002e9c90..0x002eaa60) ==== */
/* 002e9c90 (964B) marker-post-block-check (idx-of-mode-slt-via-DAT+0x29c->+0x40->
     -0x34 (f-0x38-idx); f-0x178-+-0x4c (FUN-003-cfg (f-0x-f-0-0x29c-0-0x40-0x34-
     (f-0x178-0x4c (f-0x-0x-f-break)); if f-0x178-+-0x44 <= 0.001: parse-per-block-
     (0x-0x-divisor-f-0x-0x-f-0x0x-),
    check-account -f-0x-0x-f-0x-0-0x-0x-0x-acc (f-0x178-0x44 (via fRam0048a1e0-
     -0x-0x-0x-f-0x-f-0x-0x-0x));
   check-via-idx (FUN-Cals-of-0x-0x-0x-f-0x-f-0x--0x-0x-0x-idx (f-0x-f-0x-0x-1-or-
     -processorfRes-sw-f-0x-0x-idx-f-0x-0x-0x-0-0x-0x-0x-idx-f-0x-0x-0x-0->...)
   FUN-001064b0) */
void MarkerPostBlockCheck_002e9c90(int self) { /* post-block-check */ }
/* 002ea060 (220B) set-marker-lights (idx-param_2 0/1/2: push onto f-0x70/0x74/0x78-
     array (f-0x-f-0x-0xidx-with-inset via f-0x-f-0x-) - mode-set via f+0x44 = 2)) */
void SetMarkerLights_002ea060(int self, int p2, u32 p3) { /* set-lights */ }
/* 002ea140 (284B) set-marker-offs (same shape (0/1/2 -f+0x44 = 0/1/1-per-param_3)) */
void SetMarkerOffs_002ea140(int self, int p2, long p3) { /* set-offs */ }
/* 002ea260 (368B) reset-slot-lights (f-0x3c->+0x10-array (per-f-0x-f-0x-0x-idx-
     -0x-f-0x14/f-0x-f-0x-0xsets (via f-0x50-0x-f-0x-f-0xconst-0x-f)))
     f-0xf-0x-0x-0x-f-0x-f-0x-0x-idx-f-0x-0-set (via f-0x0x-8-0x-f-0x-0x-0x-
     -0x-f-0x-set-0x-0xix-of-per-f-0x-f-0x-f-FUN-)) */
void ResetSlotLights_002ea260(int self) { /* reset-slot-lights */ }
/* 002ea3d0 (192B) aru-obj-ctor (FUN-001b10d0; vtables 0x45ea90 + 0x45ea98;
     VU0-zero f-0x1d0-0x210; copy-xform fm-local (fRam004a9510-0x1c for f+0x1d0-
     0x1dc + f-0x1e0-f-0x1ec + fRam004a9540-0x4c for f+0x1f0-0x1fc);
   f-0x220 = 0; f-0x228 = 0x3f666666; f-0x224 (0x224) = 0x3f800000; f-0x22c /
   f-0x220-f-0x-0x-0x-f-0x224) */
u64 AruObjCtor_002ea3d0(u64 self) { /* aru-ctor */ }
/* 002ea490 (100B) aru-init (f+0x228 = p4; f+0x224 = p5; f+0x22c = p1 (min 0.0);
     FUN-001b1430 (self, p3); return f+0x8) */
int AruInit_002ea490(float p1, long self, u64 p3, u32 p4, u32 p5) { /* aru-init */ }
/* 002ea500 (828B) aru-update (VU0-check flash timer (f-0x220); +dt; - on fVar2-0-
     -0x220-range (0.45/0.9): lerp-xform via FUN-001b42e0 (fStack_38-0x30) +
     FUN-001657c0 (param_2, mtx) + FUN-00164dd0; check-f+0x22c-per-f-0x-f-0x-0x-
     FUN-00164b30; FUN-001064b0) */
void AruUpdate_002ea500(float dt, u64 self) { /* aru-update */ }
/* 002ea840 (60B) aru-check (return FUN-001b2390 if f-0x224 == DAT+0x270 else 1) */
u64 AruCheck_002ea840(int self) { /* aru-check */ }
/* 002ea880 (384B) aru-pos-set (copy-arg-mtx (param_2->f+0x1d0-0x1dc); VU0-mul/rsqrt
     + local-vec (f+0x1f0-0x1fc); check-proc (xform via fRam004a9520-0x2c or fRam004a9530
     -0x3c (ABS-of-f+0x1f4-check-if < 0.99 threshold); local-buf (fStack_80-0x90;
     VU0-set + xform (fStack_40-0x64)); (f-0x-f-0x-f-0x-0x-_-fix-x (f-0x-f-0x-f-
     0x-0x-)) */
void AruPosSet_002ea880(int self, u64 *p2, u8 p3[16][1]) { /* aru-pos-set */ }

/* ==== 4: particles-widgets (0x002eaa00..0x002eb410) ==== */
/* 002eaa00 (84B) particles-widget-ctor (FUN-002e1800; vtable 0x45ea10; f-0x60 = 0;
     f-0x178 = 0xffffff x5)) */
u64 ParticlesWidgetCtor_002eaa00(u64 self) { /* particles-widget-ctor */ }
/* 002eaa60 (96B) particles-widget-dtor (vtable 0x45ea10; FUN-002e1850 (self, 0);
     FUN-00103e70) */
long ParticlesWidgetDtor_002eaa60(long self, short p2) { /* particles-widget-dtor */ }
/* 002eaac0 (352B) particles-widget-init-xml (if f-0x44 == -1: = 0xc; f-0x38 = p4;
     FUN-00141810 (p2, p3); FUN-001421b0 (0x43ae08, count); FUN-001039d0 (0x43ae20,
     count) + FUN-00141810 (str); f-0x48 = count-1; FUN-00141ca0 (0x43b3b0, f-0x64);
     per-i (0x-f-0x-f-0x-f-0x-f-0x0x14): FUN-001039d0 (0x43b3b8, i-1) +
     FUN-00142330 (str-f-0x100 (3-float) - write to f-0x168-arr (idx-mode-(
     f-0x-0x-0x)) */
void ParticlesWidgetInitXml_002eaac0(u64 self, u64 p2, u64 p3, u32 p4) { /* particles-init-xml */ }
/* 002eafc0 (232B) particle-idx-draw (FUN-002e00c0 (f-0x3c->+0x4-idx-param_2, p3,
     p4); vptr-0x6c/0x30 CALL; FUN-002e0250 (f-0x3c-f-0x-f-0x-0x-offset (per-FUN-
     params))) */
void ParticleIdxDraw_002eafc0(int self, int p2, u64 p3, u64 p4) { /* particle-idx-draw */ }
/* 002eb0b0 (40B) slot-index-set (f-0x3c->+0x10[idx-param_2] = p3 + f-0x14-idx-f-0x-
     -0x-f-0x-0x)) */
void SlotIndexSet_002eb0b0(int self, int p2, u32 p3) { /* slot-index-set */ }
/* 002eb0e0 (320B) slot-info-fun (param_2<<2; FUN-002b5610 (children-of-f-0x-0x-
     child->+0x8-arr-param_2) + FUN-002b5770; check (per-check (of-f-0x-0x-f-0x-f-
     -0x-0x); per-idx-param_3 == -1: vptr-0x34-CALL (child, f-0x178); f-0x-f-0x-f-
     0x-f-0x; (f-0x-f-0x-f-list) maybe-arg3) */
void SlotInfoFun_002eb0e0(int self, int p2, long p3) { /* slot-info-fun */ }
/* 002eb220 (108B) render-arr-set (vtables 0x45ee60/0x45ee68; PSXRenderableObject-
     internal-001b1140 (self, 0); FUN-00103e70) */
long RenderArrSet_002eb220(long self, short p2) { /* render-arr-set */ }
/* 002eb290 (196B) push-safe-check (walk f-0x0-f-0x8-arr (via f+0x8-f-0x-f-0x-FUN-
     -0x-f-0x-0x-if f-0x-f-0x-0x-f-0x-0x-f-0x--0x-idx-param_2) - set-f-f-0x-f))
void PushSafeCheck_002eb290(u64 self, int p2) { /* push-safe-check */ } */
/* 002eb360 (48B) clear-markers (zero-array 0x-f-0x-f-0x-0x-f+0x-f-0-0x18-f-0x-f-0
     (set bit0-of-f-0x4c)) */
u64 ClearMarkers_002eb360(u64 self) { /* clear-markers */ }
/* 002eb410 (124B) push-idx-check (same as 0x002eb290) */
u64 ClearMarkers_002eb410(u64 self, u32 p2) { /* push-idx-check */ }

/* ==== 5: QuadzillaOverlays (0x002eac20) ==== */
/* 002eac20 (924B) slot-button-init (QuadzillaOverlays-internal-002e0580 (p1, p2,
     p2, f-0x38); FUN-001cde00 + FUN-001cdc30 (DAT+0x2a4, f-0x64-slot);
     walk f-0x3c->+0x8-arr (f-0x-f-0x-f-0x-FUN-00103e30 (0x1c, 0x43adf0, 0x13a7) +
     FUN-002e0190 (f-0x-; walk f-0x3c->+0xc-arr (f-0x-f-0x-FUN-00103e30 (0x30,
     0x43adf0, 0x13b0) + FUN-002df2d0 (self) + FUN-00103e30 (0x4c, 0x13b1) +
     FUN-002b4f30 + PSXScreenObjects-internal-002b4920 (0x43b3c8) + vptr-CALL-0xc/
     0x68/0x02c (via arg3-str-fun) + FUN-002e; f-0x60 = param_3) */
void SlotButtonInit_002eac20(u64 self, u64 p2, int p3) { /* slot-button-init */ }

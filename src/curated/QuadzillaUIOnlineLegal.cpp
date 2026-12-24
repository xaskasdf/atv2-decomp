/* QuadzillaUIOnlineLegal - 44 funcs (UIOnlineLegal/LANParty/LoadManager pages)
 * globals: iRam00489038 (game-state ctx) DAT-00404818 cfg table slots 0x298-0x2c8
 * vtables: 0x459820 (OnlineLegal A) 0x4597a0 (B) 0x459720 (C) 0x459ca0 (Legal2)
 *          0x45d130 (LANParty)
 */

/* ==== A: OnlineLegal-page A (0x0025a6d0..0x0025ac20) vtable-0x459820 ==== */
/* 0025a6d0 (56B) increment-counter (FUN-00256c10; self+0x40++; FUN-001062e0) */
void OnlineLegalInc_0025a6d0(u64 self) { /* inc-counter */ }
/* 0025a710 (276B) draw-walk: if f+0x48 != 0: lock/unlock (vptr+i+0x24,0x28 CALLS;
   per f+0x44-entries CALL-(vptr+0x14); if page-0x40 == fs-0x0c: FUN-001d3eb0
     ( vp+0xb4, 500, 0). FUN-00106370. */
void OnlineLegalDraw_0025a710(u64 self) { /* draw-walk */ }
/* 0025a830 (56B) stringtable-free (001d28f0/001d2e20/001d29c0 on DAT_00408398/004083a0) */
void OnlineLegalStrFree_0025a830(void) { /* str-free */ }
/* 0025a8e0 (676B) init-strings: FUN-00141810/001421b0 (0x430810/0x430818/0x430830/...)
   FUN-00376c30 seed-machine; iRam00461748 as rand-seed (b17 + b16*60 + b15*360 +
     b13*86400; FUN-0036e788; FUN-0036e7a0 * 4.656613e-10); random var +1; FUN-001039d0;
   FUN-0025ab90 (mode-select 0x1c / DAT+0x298-slot0x544-0x694==4 -> 2); per-FUN-00142150,
   widget-vptr-0x1c CALL set text. Two-pass (iVar6 < 2). */
void OnlineLegalInitStrings_0025a8e0(u64 self, u64 xml) { /* init-strings */ }
/* 0025ab90 (64B) mode-select (arg==0x1c && DAT+0x298 -> +0x544 -> +0x694 == 4 -> 2; else 1) */
u32 OnlineLegalModeSel_0025ab90(u64 self, int p2) { /* mode-select */ }
/* 0025abd0 (68B) ctor-a (FUN-00256ac0; vtable 0x459820; f-0x40/0x44/0x48/0x4c = 0) */
u64 OnlineLegalCtorA_0025abd0(u64 self) { /* ctor-A */ }
/* 0025ac20 (208B) dtor-a (vtable assign; FUN-00256b00(-1); 3x widget arrays [0x44..0x4c]
     then vptr-0x8 CALL (widget, 1); FUN-00256b00(0); FUN-00103e70 if arg2) */
long OnlineLegalDtorA_0025ac20(long self, short p2) { /* dtor-A */ }

/* ==== B: OnlineLegal-page B (0x0025aeb0..0x0025b700) vtable-0x4597a0 / 0x459720 ==== */
void OnlineLegalIncB_0025aeb0(u64 self) { /* inc-counter (same as 0025a6d0) */ }
/* 0025aef0 (272B) draw-walk-b (array flat 3x歩 [0x44..]; same shape as A) */
void OnlineLegalDrawB_0025aef0(u64 self) { /* draw-walk-b */ }
/* 0025b000 (96B) nav-exit (if fs+0x0c < f+0x40-1: FUN-00256a20 (vp+0x30, 1); FUN-001064b0) */
void OnlineLegalNavExit_0025b000(u32 a1, u64 self) { /* nav-exit */ }
void OnlineLegalStrFreeB_0025b060(void) { /* str-free (same as 0025a830) */ }
/* 0025b350 (576B) init-strings-b (seed from FUN-00376c30, 4 entries flat) */
void OnlineLegalInitStringsB_0025b350(u64 self, u64 xml) { /* init-strings-b */ }
/* 0025b590 (64B) mode-select-b (same check as 0025ab90 w/ DAT+0x298) */
u32 OnlineLegalModeSelB_0025b590(u64 self, int p2) { /* mode-select-b */ }
/* 0025b5d0 (56B) ctor-b (vtable 0x4597a0; f+0x40 = 0) */
u64 OnlineLegalCtorB_0025b5d0(u64 self) { /* ctor-B */ }
/* 0025b610 (108B) dtor-b (FUN-00256b00(-1/0); FUN-00103e70 if arg2) */
long OnlineLegalDtorB_0025b610(long self, short p2) { /* dtor-B */ }
/* 0025b680 (48B) ctor-c (FUN-00256b90; 0x430890) */
u64 OnlineLegalCtorC_0025b680(u64 self, u64 p2) { /* ctor-C */ }
/* 0025b6b0 (68B) nav-exit-b (FUN-00256a20(vp+0x30, 2); FUN-001064b0) */
void OnlineLegalNavExitB_0025b6b0(u32 a1, u64 self) { /* nav-exit-b */ }
/* 0025b700 (84B) ctor-d (vtable 0x459720; f+0x40/0x44=0; f+0x4c=0x30; f+0x48=1;
     f+0x150=0xffffffff) */
u64 OnlineLegalCtorD_0025b700(u64 self) { /* ctor-D */ }
/* 0025b760 (96B) dtor-d (FUN-00256b00(0); FUN-00103e70) */
long OnlineLegalDtorD_0025b760(long self, short p2) { /* dtor-D */ }
/* 0025b900 (112B) check-d (vptr-CALL-0x98; if 0: vp-0x90 + FUN-00256a20(page, f+0x150) */
void OnlineLegalCheckD_0025b900(u32 a1, u64 self) { /* check-D */ }
/* 0025b970 (140B) nav-a (if f+0x48 != 0 && f+0x44 != 0: vptr-0x90 +
     FUN-00256a20(page, f+0x150); FUN-001d3e20 (vp+0xb4, 500, 0); FUN-00106920) */
void OnlineLegalNavA_0025b970(u64 self, u64 p2, u64 p3) { /* nav-A */ }
/* 0025ba00 (80B) bits-pack (per-bit shift-left + OR into *param_1) */
void OnlineLegalBitsPack_0025ba00(u32 *p1, int p2, int p3) { /* bits-pack */ }
/* 0025ba50 (184B) bits-unpack (per-bit shift-right + &1 into byte-array) */
void OnlineLegalBitsUnpack_0025ba50(u32 p1, int p2, int p3) { /* bits-unpack */ }
/* 0025bb10/bb60 (68B x same) mux-3 (arg == 3/2/1/0 -> 3/2/1/0 else 0) */
u32 OnlineLegalMux_0025bb10(int p1) { /* mux */ }
u32 OnlineLegalMux_0025bb60(int p1) { /* mux */ }
/* 0025bbb0 (488B) xml-read-fields (0x430ae0..0x430bd0 across f+0xc..f+0x1c/0x20/0x30/
     0x40/0x50/0x154/0x158/0x15c/0x160; FUN-001421b0/00142200/00142250/00141ca0;
   float-defaults 0x3f800000 for the 4x4-matrices) */
void OnlineLegalXmlRead_0025bbb0(u64 self, u64 xml) { /* xml-read */ }
/* 0025bda0 (100B) dispatch-tables (PTR_LAB_00430be0 / 0x430c00 based on arg2==0/
     non-0, len 7/9) */
u64 OnlineLegalDispatch_0025bda0(ulong p1, long p2) { /* dispatch */ }

/* ==== C: QuadzillaUIPageLANParty (0x0025be60..0x0025c680) vtable-0x45d130 ==== */
/* 0025be60 (552B) ctor-LAN (FUN-002329d0; vtable; FUN-00151d60 + ContainerList-
     internal-00151d90 (this+0x414, 2, 0x10); init f+0x388/0x38c/0x39c/0x3e0-0x3f4/
     0x3f8-0x408/0x410-0x414/0x428-0x444; per-slot (4) : 4c0..0x4cf/0x4d0..0x51f;
   float-default 0x3f000000 / 0x3dcccccd; f+0x55c = DAT+0x298; f+0x550/0x554 = 0) */
u64 LANPartyCtor_0025be60(QuadzillaUIPageLANParty *self) { /* ctor-LAN */ }
/* 0025c090 (268B) dtor-LAN (FUN-002b48b0 per-children; f+0x410 vptr-0x8 CALL;
     FUN-002559d0; FUN-00103f20 (f+0x41c); FUN-00232ab0 (this, 0); FUN-00103e70) */
long LANCPartyDtor_0025c090(void *self, short p2) { /* dtor-LAN */ }
/* 0025c510 (344B) check-LAN (vptr-0xf0 CALL if f+0x550 != 0 && slotc+0x544 != 0 &&
     param_3 == 0x2a && f+0x428 == 0x8b; switch on 0x23/0x24/0x25/0x26/0x29/0x2a;
   FUN-00255180 (DAT+0x2ac, mode, 0); f+0x3e0 = 0) */
u32 LANPartyCheck_0025c510(QuadzillaUIPages *self, u64 p2, int p3) { /* check-LAN */ }
/* 0025c680 (208B) draw-LAN (FUN-0025d420; check f+0x234-slot (0x180/0x184/0x188) state
     of lobbies; FUN-002b4bd0 per-children; FUN-00106370) */
void LANPartyDraw_0025c680(QuadzillaUIPages *self) { /* draw-LAN */ }

/* ==== D: Online 流-2 / legal-mgr (0x002a9cf0..0x002aabd0) vtable-0x459ca0 ==== */
/* 002a9cf0 (92B) push-string (append up to arg3 chars to buf at self+0x564, max
     9999, at self+0x2c78 counter) */
void OnlinePushStr_002a9cf0(int self, long str, int len) { /* push-string */ }
/* 002a9d70 (160B) player-join (push 0x100; FUN-002a9220 (f+0x560, f+0x564);
     FUN-00234210 (row); FUN-002a94d0; FUN-0036fb98 mode-0x13-vptr-0x8c CALL;
     f+0x2c80 = 2) */
void OnlinePlayerJoin_002a9d70(u64 self, u64 p2, long p3) { /* player-join */ }
/* 002a9e10 (92B) net-update (push 1000 + push-const 0x435568; f+0x2c7c++) */
void OnlineNetUpdate_002a9e10(u64 self, u64 p2) { /* net-update */ }
/* 002a9e70 (184B) mode-mgr (if f+0x2c7c == 0 push 0x435570-str; FUN-00234210 row-0x14/
     row-10; f+0x2c80 = 4) */
void OnlineModeMgr_002a9e70(u64 self) { /* mode-mgr */ }
/* 002a9f30 (12B) set-state (f+0x2c80 = 5) */
void OnlineSetState_002a9f30(int self) { /* set-state */ }
/* 002a9f40 (52B) ctor-legal2 (FUN-0025be60; vtable 0x459ca0) */
u64 OnlineLegal2Ctor_002a9f40(u64 self) { /* ctor-legal2 */ }
/* 002a9f80 (96B) dtor-legal2 (vtable; FUN-0025c090 (self, 0); FUN-00103e70) */
long OnlineLegal2Dtor_002a9f80(long self, short p2) { /* dtor-legal2 */ }
/* 002a9fe0 (76B) nav-open (FUN-0025d700 (self, 0x435590); f+900 = 0;
     FUN-00151e10 (this+0x414, 3) */
u64 OnlineNavOpen_002a9fe0(u64 self) { /* nav-open */ }
/* 002aa030 (724B) page-init (FUN-00233f60; FUN-002559d0; if f+0x55c->+0x1a10 ==
     8: FUN-00233ce0 (1, 4, 0) + FUN-0033f10; else 3/2/1 per mode; FUN-001039d0 +
     FUN-00189bf0; loop FUN-00234210 (row) vptr 0x8c/0x18 CALL on 4 rows;
     f+0x560/0x564 = 0; FUN-002aa310; vptr-CALL-0xec (100, 2, 0, 1, 1)) */
void OnlinePageInit_002aa030(u64 self) { /* page-init */ }
/* 002aa310 (1660B) results-build (per mode / per place (1st/2nd/3rd): FUN-00234210
     rows 1-4; DAT_0040ff70-0x0040ff84 table with FUN_002f63c0 / FUN_002f65b0 mode
     counters; FUN_002f5980 race-name-to-str; FUN_001039d0 + FUN-00189bf0 with
     s_You_came_in_{first,second,third}_place_00435620/40/60; table-walk per-player) */
void OnlineResultsBuild_002aa310(u64 self) { /* results-build */ }
/* 002aa990 (480B) animate-banner (FUN_00165420 (f+0x560->child+0x68, 0, <vec>, 0);
     VU0-ops: FUN-002a9f80-launch-in; FUN-002a9f80-launch-in; _vmul/_vaddbc/_vaddabc/
     _vmaddbc/_qmfc2; float-limiters: 0.75 <= fVAR / 0.9 threshold; f+0x564 -= arg1;
     FUN-0025c750 (arg1, arg2)) */
void OnlineAnimateBanner_002aa990(float p1, u64 self) { /* animate-banner */ }
/* 002aab70 (252B) check-intro (FUN-00234110; f+0x550 == 0 && p3 == 0x2a &&
     arg1 != f+0x248: FUN-00323ac0 + FUN-00323a20 - wait-check; vptr-200-CALL;
   f+0x234->+0x184 = 7; +0x17c = 0x36; f+0x55c->+0x1a10 = 8; f+0x3e0 = 1;
     FUN-0025c510) */
void OnlineCheckIntro_002aab70(u64 self, long p2, long p3) { /* check-intro */ }

/* ==== E: QuadzillaUILoadManager internals ==== */
/* 0025a100 (1488B) load-layout-items (items 0-10 with FUN-001039d0 + FUN-0036f8b8
     (conf-check); FUN-00103e30 (0x4c, 0x4301d0, ...) per-item lookup (0x5db/0x6a5/
     0x725/0x7ab/0x6a5/0x6ae...); FUN-002b4f30 / FUN-001412c0 / FUN-001bab60; widget-vptr-
   0xc CALL (str, len); set-layout (via vptr-0x24/0x54/0x68/0x34/Calls) */
void LoadMgrLayoutItems_0025a100(int self) { /* load-layout-items */ }
/* 0025acf0 (436B) enter-layout (FUN-00256b90; DAT+0x2c0 == 0 smoke-check on
   DAT_00408398 str-table; FUN-00256040 + FUN-00255f30; FUN-001d3e20; iRam00499038
     smoke-check + FUN-001bab60; PTR_s_tradegothic_boldcondensed_22s_00408650 font-
   select (FUN-001cde00/001cdc30); f+0x50 font;
   FUN-00103e30 (0x440, 0x6ae); Parameterblocks-internal-00141630/00141310;
     FUN-0025b060) */
void LoadMgrEnter_0025acf0(u64 self, u64 p2) { /* enter-layout */ }
/* 0025b0a0 (680B) load-layout-ofs-items (3 items (0/1 at +0x44; 2 at +0x4c);
     positions 0x439d8000/0x43140000/0x42dc0000 (float-y calc 315 + iVar7*0x17);
   FUN-0025b350 if DAT+0x298->+0x1a14 == 0)) */
void LoadMgrLayoutOfs_0025b0a0(u64 self, u64 p2) { /* load-layout-ofs */ }
/* 0025b7c0 (320B) begin-load (f+0x40 = p2; FUN-001d3eb0; FUN-0036fb98 (param_3);
     min 0x103; FUN-00370160 (f+0x4c, str); f+0x48 = p5; f+0x150 = p4;
     FUN-00103e30 (0x208, 0x7ab); PSXMediaControl-internal-0018a260/0018a510;
     FUN-00105fa0 (self, f+0x44, 0xffffffff) */
void LoadMgrBeginLoad_0025b7c0(u64 p1, u32 p2, u64 p3, u32 p4, u32 p5) { /* begin-load */ }
/* 0025c1a0 (852B) build-layout (UIPage-internal-00232c30; per-slot (4) widgets
     via FUN-00103e30 + FUN-002b47f0 (f+0x408/0x3f8); PSXScreenObjects-internal-
   002b4920 (0x430c78/0x430c88/0x430ca0/0x430cc0); dimensions (0x43660000/0x43800000/
   0x442a0000); PTR_s_tradegothic_boldcondenseditalic__00408658 (font-select);
     f+0x410 widget-vptr-0xc CALL (0x430ce0, 0x430d08);
     vptr-CALL-0xdc (0xc3898000) / vptr-CALL-0xe4/0xa4/0xe0 (get-screen-size);
     FUN-00234210 + FUN-00189c30 + FUN-0036fa00 (f+0x448); f+0x380 = p3) */
void PagesBuildLayout_0025c1a0(u64 self) { /* build-layout */ }

/* Batch5: mini-modulos (overlay/objective/camlock/returnparent/overlaymenu/eorstats) */

/* ==== QuadzillaMenuItem_OverlaySelector == 3 funcs (vtable 0x45dab0) ==== */
u64 OverlaySel_ctor_002c7700(QuadzillaMenuItem_OverlaySelector *self) { /* ctor */ }
long OverlaySel_dtor_002c7740(QuadzillaMenuItem_OverlaySelector *self, short p2) {
  return self; }
/* 002c77a0 (956B) INPUT (keys 0/1): overlay-mode-mux de parent->0xc0->0x128
   (values 2/1/0 y de-args-cascada-de-bit-checks-de-parent-0x84-0x12c-args);
   per-elem-of-0x48-array-0x14-list: (if-field-0x44 == 0xb + 0x-mux-arg-match:
     byte-0x4c-set/clear-args (per-«-«-«-«-''- de-la-cas-e-«-« (bit-«-\\*)
     (si-* (lt-1), fun-arg-«-« (element-vtable-0x18-call + 002c9710-add-«-«;
   (si-bVar3: per-parent-0xd8-args-of-0xa4-count-slots: (si-short-0x38-match:
     field 0x48 = 1 (break!);
   (final-checks: (0x1a15-byte-pack (0xf7-ef-8x0x-f-args-mixed-config)). */
u32 OverlaySel_input_002c77a0(u64 self, long p2, u64 p3) { /* input */ }

/* ==== QuadzillaMenuItem_ObjectiveSelector == 3 funcs (vtable 0x45daf0) ==== */
/* 002c71d0 (112B) ctor: base-002c5880 + list-0x48-init + FUN-002c9410-add;
   002c7240 (116B) dtor (libera 0x50-list);
   002c72c0 (396B) INPUT (keys 0/1): per-0x48-array-de-args:
     FUN_001514d0 (set-sound (arg-0xfffffffffffffffb = -5 / key-1: 5!) +
       (si-match-vs DAT-0x2dc-arg: field-0x6a8-arg = elem-0x34; elif-match-0x2d8:
         field 0x6a4 = elem-0x34 (PER-PKGS!); 002c5a40-«-«-0/1-arg; */
u64 ObjSel_ctor_002c71d0(int self, u64 p2, u64 p3) { /* ctor + list-init */ }
long ObjSel_dtor_002c7240(long self, short freeFlag) { /* dtor */ }
u32 ObjSel_input_002c72c0(u64 self, long p2, u64 p3) { /* input keys 0/1 */ }

/* ==== QuadzillaMenuItem_CameraLockSelector == 3 funcs (vtable 0x45da50) ==== */
u64 CamLockSel_ctor_002c7de0(u64 self) { /* ctor */ }
long CamLockSel_dtor_002c7e20(long self, short freeFlag) { /* dtor */ }
/* 002c7e80 (476B) INPUT (keys 0x20/4):
   key-0x20: parent-0x34-vtable-0x94-call (args (field-0x108 == 0)-«-launch-mode!)
     + beep-0x110-2;
   key-4: (de-arg-0x38 == 0-check (args-«-«-de-«-«-«-«-la-0x1_0x-ар-« ( «-
       (si-cRam-0x-«-de-«-args-«-«-byte-0x7d8 == 0-check:
         (parent-DAT-0x29c-vtable-0x1a0-call (args 0, arg8, 0) + elem-vtable-0x7c +
         (parent-DAT-0x29c-vtable-0x128 (args 0-clear-sound ( el-main;
       elif parent-0x79c != 0 (config-ready-check!: same ( de-género!
       (padre 0x34-vtable-0x78-call (args-fieldito-«-« (« -0-x-“-«; */
u32 CamLockSel_input_002c7e80(u64 self, long p2, u64 p3) { /* input */ }

/* ==== QuadzillaMenuItem_ReturnToParent == 3 funcs (vtable 0x45db10) ==== */
u64 RetParent_ctor_002c6f50(QuadzillaMenuItem_ReturnToParent *self) {
  /* ctor: field-0x48 = 0xffff (still-arg-«! */ }
long RetParent_dtor_002c6f90(QuadzillaMenuItem_ReturnToParent *self, p2) {
  return self; }
/* 002c6ff0 (468B) INPUT (keys 0x22/4):
   key-0x22: parent-0x34->0x140 = 1 + (de-DAT->0x298->0x36d-0-check: FUN-002be370
     (arg-pack-0x6-or-field-0x100-arg->0x178-args) + FUN-002be3c0-arg-0 +
     parent-0xf8-vtable-0x78-call (args parent-0xdc-field + self-0x88-field) +
     element-vtable-0x7c-loop; (de-key-arg mode-checks: 002c5a40-or-sound-«...;
   key-4: (si-cRam-0x-7d8-«-de-arg-(得的：- (FUN-002fd200 (arg-0x0x48-« - la-args-«);
     field-0x13c-args-de-«;
     (si-param_3 != 0: parent-vtable-0x1a0-call (args 0, arg8, 0, 0-args)-«-«-
     field-0x34-arg-«-0x13c = 1; 002c5a40-2-args-«. */
u32 RetParent_input_002c6ff0(u64 self, long p2, long p3) { /* input */ }

/* ==== QuadzillaMenuItem_OverlayMenu == 2 funcs (vtable 0x45da70) ==== */
long OverlayMenu_dtor_002c7cd0(long self, short freeFlag) { /* dtor */ }
/* 002c7d30 (168B) INPUT (keys 0/1): parent-0x34->0x110-field-args-check:
   (de-arg-fieldo-pkgs-elements (d-e (element-« (fun-pkgs-args;
     (if-arg-elemento-vtable-as-arg-«-« (arg-4-fam-fcpck-« de-lee;
     (si-parent->0x298->0x544 != 0-arg-check-de-0-в: byte-0x6a0-arg-pkgs
       (de-a-p-equiv-fills (ARG-pkgs-last-«+-1 (0x-«-«;
     002c5a40-args-pkgs-beep; */
u32 OverlayMenu_input_002c7d30(int self, long p2) { /* input */ }

/* ==== QuadzillaMenuItem_EndOfRaceStats == 5 funcs (vtables 0x45d9f0/0x45d9d0) ==== */
u64 EOR_ctor_002c8480(u64 self) { /* field-0x48 = 0; 0x4c = 1; */ }
long EOR_dtor_002c84c0(long self, short freeFlag) { /* dtor */ }
u64 EOR_ctorB_002c8530(u64 self) { /* ctor-B (vtable-0x45d9d0 + fields 0x48-0x54-clear) */ }
long EOR_dtorB_002c85d0(long self, short freeFlag) { /* dtor-B */ }
/* 002c8630 (1428B) INPUT (keys 4/1/0-cascada-de-fm-bits:
   key-4: sprintf (0x4386e8, field 0x16-idx) + FUN-003313b0-args (get-fam-pkgs-c);
     FUN-00331f50 (parent-0x560 (FAM-mux-args) (de-(0x-«-per-elements-«-ç;
     per-4-player-elements-« (byte-0x554-args-of-args-«: (count-pkgs);
     (sprintf 0x4386f0-arg + lost-of-strcmp-no-match: strcpy-max -8-args-args-la count->0x- « (
     (de-iStack-4 (field-0x16-args-counts-carga!
       si > 3: (parent->0x38-RETURN-checks (fun-args-l (config!): (de-parent-«:
         o၂8-sound-arg-pkgs; sino: (per-« element-de-l(args (-fun
       lVar5 = FUN_00331f50-args (args-dm: sino-lost-args-by-arg-«-arg
    (de-pkgs-config: (aiStack-30= (args-arg-arg-of-el-kit-pairs-per-cnt (0. 1 –
        (de-х (FUN-002deb30 (args field-0x-«-l- elements-args-f -de-args-x- arg-function-pack:
      SPR-cfg (FUN-002c8bd0-args-per-arg-fam-*;
      (aiStack-30-«- «-«- (per-«-pack-of-counts-«-«-; arg-«-de-elems-- de-arg-pkgs f;
      FUN-002bcaa0-args (el zombie (0x-«-«-«-famil_Event-«;
      FUN-00333360 (args (de-config (args (el-arg-«- args); ( x-“-«-íos) ("-"-«; 0 */
u32 EOR_input_002c8630(u64 self, long p2, u64 p3) { /* input keys 4/1/0 */ }

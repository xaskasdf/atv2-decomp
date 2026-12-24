/* Batch3: mini-modulos — BaseObject + Settings_Game + WidgetRotate + 5x ProfileView */

/* ==== BaseObject == 6 funcs ==== */
/* 00107060 (36B) vtable-registrar: FUN-0034d9f0 (0x451670-0x451900-0x460ef0-0x460ef0!) */
void BaseObj_register_00107060(void) { /* registrar-vtables */ }
/* 001070a0 (84B) ctor (vtable-0x451b90): byte-0x30-bit0-set + fields-0x34-0x38 = 0 */
u64 BaseObj_ctor_001070a0(BaseObject *self) { /* ctor */ }
/* 00107100 (96B) dtor: base-00105c10 + free; 00107160 (92B) BITSTR-PAIR-ctor (de-
     vtable-0x451b40 + 2-fun-001073c0 + bit-clear); 001071c0 (120B) BITSTR-PAIR-dtor
     (fam-vtable-0x-«- (“-“-«-free-de-0x1c-0x8-args-de-cg-arg);
   thunk_FUN_0034d970: (puRam-0x4fd7b8-chain-walk-de-pkgs (puVar1-0xf-args-release-mode that). */
long BaseObj_dtor_00107100(BaseObject *self, short freeFlag) { /* dtor */ }
int BitstrPair_ctor_00107160(int self) { /* ctor */ }
long BitstrPair_dtor_001071c0(long self, short freeFlag) { /* free+base */ }

/* ==== QuadzillaUIPageSettings_Game == 5 funcs (vtable 0x45c210) ==== */
u64 PageSettingsGame_ctor_00286330(u64 self) { /* base-0025be60 */ }
long PageSettingsGame_dtor_00286370(long self, short freeFlag) { /* dtor */ }
/* 002863d0 (72B) CREATE: base-0025c1a0 + FUN-0025d700 (0x434640-name-tag) +
   FUN-00151e10 (add-to-0x414-list, idx-3 (3-indexilla-cfg!) */
u64 PageSettingsGame_create_002863d0(u64 self) { /* create */ }
/* 00286420 (228B) INPUT (per-param_2-0x428 == 0 + 0x550 == 0-checks):
     key-0x29 (si-param_2 == 0): vtable-0xc8-call (arg 1) + field-0x3e0 = 1;
     key-0x2a: char-0x1a0f-arg = param_2 + vtable-0xc4-call (arg 0x11, 1, 1)
       (SOUND-0x11-ID-trigger!); lattice-64x-«-«; */
void PageSettingsGame_input_00286420(QuadzillaUIPages *self, long p2, long p3) {
  /* FUN-00234130-1 (my-«- («-la-on-pack-«-pre-clear */ }
/* 00286510 (176B) ELEMENTS-TICK: per-4-of-parent-args (elem-vtable-0x48-get):
     FUN-00233ca0 (args-arg-1/2-per-missing-vs-present-checks!);
     base-0025c750; */
void PageSettingsGame_tick_00286510(QuadzillaUIPages *self, u64 buf) { /* tick */ }

/* ==== UIWidgetSoultreeRotate == 4 funcs (vtable 0x458d70) ==== */
u64 SoultreeRotate_ctor_00234ed0(u64 self, u32 p2, u64 p3) {
  /* base-00105b30 + field-0x30 = param_2 + fields-0x34-0x60 (12 ints) = 0 */ }
long SoultreeRotate_dtor_00234f50(long self, short freeFlag) { /* dtor */ }
/* 00234fb0 (160B) CREATE (parse 0x42dff0-0x42e030-fields) + field-0x34 = param_2 */
u64 SoultreeRotate_create_00234fb0(UIWidgets *self, u32 p2, u64 buf) { /* create */ }
/* 00235050 (116B) TICK: field-0x38 = 1 (ENABLE!);
   (si-field-0x3c-or-0x40 == 0-check: (si-0x3c != 0: vtable-0x24-call de-cascada!
   else: vtable-0x1c-call de-cascada!); */
void SoultreeRotate_tick_00235050(UIWidgets *self) { /* tick */ }

/* ==== QuadzillaUIPageProfileView_Champ == 4 funcs (vtable 0x45b3c0) ==== */
int PageProfileViewChamp_ctor_00298300(int self) { /* FUN-0025d700 (arg 0x434d70) */ }
long PageProfileViewChamp_dtor_00298350(long self, short freeFlag) { /* dtor */ }
void PageProfileViewChamp_tick_002983b0(u64 self) {
  /* FUN-002f58d0 (DAT-0x2c8-args-0-0) + FUN-002f59f0 (arg-5) + base-002960d0 */ }
/* 00298410 (308B) INPUT (keys 0x23/0x24-per-0x550-check-«-byte-0x17d-«:
   FUN-00293bb0 (0x2d-0x23 / 0x26-0x1c) + field 0x3e0 = 1 + base-00296e60. */
void PageProfileViewChamp_input_00298410(u64 self, long p2, long p3) { /* input */ }

/* ==== QuadzillaUIPageProfileView_ProEnduro == 4 funcs (vtable 0x45afc0) ==== */
int PageProfileViewProEnduro_ctor_00298be0(int self) { /* 0x434dc0-name */ }
long PageProfileViewProEnduro_dtor_00298c30(long self, short freeFlag) { /* dtor */ }
void PageProfileViewProEnduro_tick_00298c90(u64 self) { /* FUN-002f59f0-arg-6 */ }
/* 00298cd0 (316B) INPUT (keys-0x23-0x24-args-cascade-checks-«:
   FUN-00293bb0 (0x26-0x1c / 0x2a-0x20-arg-calls) + field-0x3e0 = 1 + base. */
void PageProfileViewProEnduro_input_00298cd0(u64 self, long p2, long p3) { /* input */ }

/* ==== QuadzillaUIPageProfileView_AmEnduro == 4 funcs (vtable 0x45b0c0) ==== */
int PageProfileViewAmEnduro_ctor_002989b0(int self) { /* 0x434da8-name */ }
long PageProfileViewAmEnduro_dtor_00298a00(long self, short freeFlag) { /* dtor */ }
void PageProfileViewAmEnduro_tick_00298a60(u64 self) { /* FUN-002f59f0-arg-1 */ }
/* 00298aa0 (316B) INPUT (keys-«-args-cascade-checks: FUN-00293bb0 (0x27-0x1d /
   0x2b-0x21) + field-0x3e0 = 1. */
void PageProfileViewAmEnduro_input_00298aa0(u64 self, long p2, long p3) { }

/* ==== QuadzillaUIPageProfileView_ProNats == 4 funcs (vtable 0x45b1c0) ==== */
int PageProfileViewProNats_ctor_00298780(int self) { /* 0x434d98-name */ }
long PageProfileViewProNats_dtor_002987d0(long self, short freeFlag) { /* dtor */ }
void PageProfileViewProNats_tick_00298830(u64 self) { /* FUN-002f59f0-arg-0 */ }
/* 00298870 (316B) INPUT (keys-cascade-«-«: FUN-00293bb0 (0x2a-0x20 / 0x28-0x1e); */
void PageProfileViewProNats_input_00298870(u64 self, long p2, long p3) { }

/* ==== QuadzillaUIPageProfileView_AmNats == 4 funcs (vtable 0x45b2c0) ==== */
int PageProfileViewAmNats_ctor_00298550(int self) { /* 0x434d88-name */ }
long PageProfileViewAmNats_dtor_002985a0(long self, short freeFlag) { /* dtor */ }
void PageProfileViewAmNats_tick_00298600(u64 self) { /* FUN-002f59f0-arg-4 */ }
/* 00298640 (316B) INPUT (keys-cascade-«: FUN-00293bb0 (0x25-0x1b / 0x29-0x1f); */
void PageProfileViewAmNats_input_00298640(u64 self, long p2, long p3) { }

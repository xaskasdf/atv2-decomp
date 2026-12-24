/* Batch6: mini-modulos (generalinfo/light/psxsoundgroup/microprog/gasbrake) */

/* ==== General_Info == 2 funcs (modulo 0x199b) ==== */
/* 00199bf0 (220B) GPS-STATE-MUX: cRam-fresh-check (init-0x497b40-0xffffffff);
   iVar1 = parent-0x489038-0x38-0x48-fieldo (ITEM-count!):
       *(field-0x124-of-idx-args == 0: field-0x128 = 0 (not-load!); si-arg-no:
         field-0x128 = 1 + (FUN-001c02d0 (parent-0x-«-0x23c-arg-fam-de-args-6x-1
         fieldo-0x240 = *(elem-0xdc * 4 + uParam-0x189038-0xc);
   FUN-00106240-base-refresh; */
void GenInfo_stateMux_00199bf0(u64 self) { /* state-mux */ }
/* 00199cd0 (676B) DISPLAY-ACCELEROMETER (per-args-parent-«...); */
void GenInfo_displayAccel_00199cd0(int self, float *p2, u64 p3, long p4) { /* disp */ }

/* ==== Light == 2+ funcs ==== */
/* 00203ac0 (148B) LIGHT-TYPE-STRCMP (vs-0x429df0/0x429df8/0x429e08/0x429e18:
   4/2/1/3 (mode-tags-de-«-в-«- легких-arg-fam-«; */
u32 LightMode_check_00203ac0(u64 self, u64 param_2) { /* type-mux */ }
/* 00203b80 (112B) dtor-base. */
long Light_dtor_00203b80(long self, short freeFlag) { /* dtor */ }

/* ==== PSXSoundGroup == 2 funcs (0x151a10/0x151c20-init-cap + list-dtor) ==== */
u32 SndGrp_init_00151a10(int list, int cap, u32 tag) { /* resize-alloc (tag-0x41) */ }
u32 SndGrp_init_00151c20(int list, int cap, u32 tag) { /* same-tag */ }
long SndGrp_dtor_00151830(long self, short freeFlag) { /* dtor */ }

/* ==== MicroProgramStringTable == 2 funcs (vtable-0x454650) ==== */
/* 001ade20 (276B) CREATE: base-001ae000 + vtable-0x24-calls-args-de-0x422f00-tag
   family-de-tags-0x1c-0x1d-0x1e-0x1f-0x3b-0x3a-0x3a-0x1b-args-pkgs- «- « - «-«; */
int MicroProgTbl_ctor_001ade20(int self) { /* register-tags-0x-«! */ }
long MicroProgTbl_dtor_001adf40(long self, short freeFlag) { /* dtor-de-commented-... */ }
/* 001ae150 (872B) StringTable-internal-load (max-items-of-pool!); */
long StringTable_load_001ae150(int self) { /* load-strings */ }

/* ==== Gas_and_Brake == 1 func ==== */
/* 00220e70 (432B) SPLIT-SORT-PKG: FUN-0036dd98 (copy-4-field-bits) + sort-de-args:
   count-field-sorted-pkgs + (si-item-измен-«:
     (copy-de-arg-of-sorted->0x220100-tag-pkg + field-values (args--«-«...

     (per-4-of-parent-0xc0->args-de fields-0x174-args-de-items-la-vtables-« (el....
oking-sound-pkgs. */
void GasBrake_splitSort_00220e70(int self) { /* sort-pkg */ }

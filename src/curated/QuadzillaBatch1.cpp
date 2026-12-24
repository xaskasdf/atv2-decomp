/* Batch1A: mini-modulos curados (cada seccion = un modulo) */

/* ==== QuadzillaUIPageCredits == 2 funcs (vtable 0x45bf10) ==== */
u64 PageCredits_ctor_00289510(u64 self) { /* base-0025be60 + field-0x3e4 = 1 */ }
long PageCredits_dtor_00289550(u64 self, short freeFlag) { /* base-0025c090 + free */ }

/* ==== SoundInterface == 2 funcs (vtable 0x451ad0) ==== */
/* 00107240 (120B) ctor: fields 0x114-0x128 (6) = 0 + FUN-0036fa00 (name-0x41da00) */
int SoundInterface_ctor_00107240(SoundInterface *self) { /* ctor */ }
long SoundInterface_dtor_001072c0(SoundInterface *self, short freeFlag) { /* dtor */ }

/* ==== GR_BitString == 3 funcs (vtable 0x451c20) ==== */
u64 GRBitString_zero_001073c0(u64 self) { /* 4-int zero */ }
u64 GRBitString_ctor_001073f0(u64 self) { /* vtable + field-0-1 */ }
long GRBitString_dtor_00107410(long self, short freeFlag) { /* dtor */ }

/* ==== ContinuousAnimObjectSounds == 2 funcs (vtable 0x456ad0) ==== */
u64 CASounds_ctor_00205860(u64 self) { /* fields 0x30/34/38 = 0 */ }
long CASounds_dtor_002058a0(u64 self, short freeFlag) { /* free arr + base */ }

/* ==== PhysicsObjectStaticModel == 2 funcs (vtable 0x456890) ==== */
u64 PhysStaticModel_ctor_00207420(u64 self) { /* fields 0x30/34 = 0 */ }
long PhysStaticModel_dtor_00207460(long self, short freeFlag) {
  /* per-0x30-element-vtable-4-0x8-pos-matrix-layout = 1 + arr-free + base */ }

/* ==== QuadzillaMenuItem_ExitMenu == 4 funcs ==== */
/* 002c5fe0 (52B) ctor (vtable-0x45dc30-base-002c5880); 002c6020 (96B) dtor;
   002c6080 (104B) INPUT (key-4): FUN-002b93b0 (per-parent-de-fieldo-0x34-bind) +
     FUN-002c5a40 (sound-2); 002c60f0 (52B) ctor-B (vtable 0x45dc10). */
u64 ExitMenu_ctor_002c5fe0(u64 self) { return self; }
long ExitMenu_dtor_002c6020(long self, short freeFlag) { return self; }
u32 ExitMenu_input_002c6080(u64 self, long p2, u64 p3) { return p2 == 4; }
u64 ExitMenu_ctorB_002c60f0(u64 self) { return self; }

/* ==== QuadzillaMenuItem_RestartEvent == 2 funcs ==== */
/* 002c6190 (248B) INPUT (keys 0/1): FUN-002f9600 (DAT-0x2e0-args-0/1-1) (restart)
   + element-vtable-0x2c-0x8-call (0) + field-0x34-0xfc = 1.5f + 002c5a40-sound. */
long RestartEvent_dtor_002c6130(long self, short freeFlag) { return self; }
u32 RestartEvent_input_002c6190(u64 self, long p2, u64 p3) {
  /* restart-mode per-key dispatch */ }

/* ==== AmbientSounds == 3 funcs (vtable 0x456b50) ==== */
/* 002054f0 (144B) ELEMENTS-TICK: per-0x30-count-de-0x34-list-str-0xc:
     Scene_internal_00205230 (per-element args) + FUN-00105fa0 (arg-2); */
u32 ASounds_tick_002054f0(u64 self, u64 param_2) { return 1; }
/* 00205580 (60B) ctor (fields 0x30/0x34 = 0); 002055c0 (128B) dtor. */
u64 ASounds_ctor_00205580(u64 self) { return self; }
long ASounds_dtor_002055c0(u64 self, short freeFlag) { return self; }

/* ==== QuadzillaMenuItem_RaceOverMenuControl == 3 funcs (vtable 0x45da30) ==== */
u64 RaceOverMenu_ctor_002c8060(u64 self) { return self; }
long RaceOverMenu_dtor_002c80a0(long self, short freeFlag) { return self; }
/* 002c8100 (156B) INPUT (key-4): si-parent-0x38 != 0: element-vtable-0x7c + 
   parent-0x38-vtable-0x78-call (args-self-0x34-self->0x88) + 002c5a40-sound-2 */
u32 RaceOverMenu_input_002c8100(u64 self, long p2, u64 p3) { return p2 == 4; }

/* ==== WeatherInfo == 1 func ==== */
/* 00209310 (324B) WEATHER-TICK: per-parent-0x38-count-of-args:
   FUN-0020c850 (get-elem) + (auVar-5 = lqc2 (parent-0x34-400-arg))
     (auVar-6 = lqc2-elem-0x8-vec) (auVar-5 = vmul-dot-product!);
     (si-neg: bit-clear de byte-0x1d8 (no-rain); else bit-set 0x4-snow +
     FUN-0019ab90 (pos-set-pkg (fields-0x180-0x188 + args-vec). */
void WeatherInfo_tick_00209310(u32 self, u64 param_2) { /* tick */ }

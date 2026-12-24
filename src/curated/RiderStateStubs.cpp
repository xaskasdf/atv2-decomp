/* RiderStateStubs.cpp - legacy stub entries kept from the old
 * CollisionCharacter.cpp (never compiled; their code is not curated):
 * the rider state machine (0x2d8740-).
 * The old file began inside an entry:
 *
    si-idx != 0xff: si-field-0x38-time-dif < DAT-0x408778-arg-idx-0x10): */
u32 RiderLanding_check_002d8a20(int self) {}

/* 002d8a80 (288B) AIR-BURST-SETUP (per-param_2-check): (0x4e0-idx-of-2fc-list):
     if-field-0x4d8 == 0 + (field-0x4d4 != 0 && elem->0x2b0 < 1.0):
       fVar2 = 1.0 + (fin); else: field-0x4d4 = 0 + fVar2 = 1 - elem->0x854-elem;
       fVar3 = elem->0x858-elem; si-ambos-vals-positivos-args-lac (0x9e4-float
         check: field-0x4d8 = 0 = fin);
     FUN-00313700 (air-setup-args + FUN-00313d50 (set-args elem-0x854/0x858-args + 
       field-0x4dc)! */
void AirBurst_setup_002d8a80(u32 vol, int self) {}

/* 002d8ba0 (688B) RIDER-STATE-MACHINE-TICK (per-param_2-dt):
   - cRam-0x461538-fresh-init-check (init-0x4a9478-0xffffffff);
   - (si-field-0x24c->0xd0 == 0-checked):
       field-0x3c4 = elem->0x87c * -0.5 + 0.5; field-0x3c8 = (elem->0x880 + 1.0) * 0.5;
       (si-field-0x4e4 != 0xff): si-elem-0x38 <= field 0x3fc-check: FUN_0024db30
         (dump-args (1) + field-0x4e4 = 0xff);
       (if-field-0x40c != 0xff && field-0x3d8 >= 1.0: field 0x40c = 0xff);
       if-0x40c == 0xff: if-field-0x4f0 == 0:
         if-0xe4-idx == 0xff:
           si-elem-0x178->0x4c == -1.0-or-elem-0x860 != 0: field 0x408 = 0;
           elif elem-0x908 == 0: field 0x408 = 3;
           elif elem-0x150->0x288 < field-0x3d0-check: field 0x408 = 1;
           else: field 0x408 = 2;
         else: field 0x408 = 4 + field-0x3fc += dt;
       else: field 0x408 = 5 + field-0x400 += dt;
       else: field 0x408 = 6;
       FUN-002d8e50 (core-setup-tick!);
       (si-bit5 de elem-0x30 + elem-0x908 != 0:
         if-field-0x5bc > 0.0: -= dt; else: field 0x5bc = 0.5f
           + (si-bit6 de elem-0x30: FUN-0024db30 (args field-0x34 + bit-1)
           + FUN-0024d690 (dump-score (int)elem-0xfc (field-0x34) + args-1);
           parent-vtable-0x150-call (args elem-0x30!)); */
void RiderState_tick_002d8ba0(float dt, u64 self) {}

/* 002d8e50 (1572B) RIDER-STATE-CORE (per-param_2-dt): função-with-. */
void RiderCore_tick_002d8e50(float dt, u64 self) {}

/* 002d9530 (216B) RIDER-STATE-SUB-TICK (per-param-lut):
   (de-“-”-“-“-“-«-«-&-«-“- 0x-a-« («-el-t- 2x-0-“-la-« -1.</
void RiderSub_tick_002d9530(float param_1, u64 self) {}

/* 002d9870 (240B) RIDER-STATE-SUB-config-load */
void RiderSub_load_002d9870(int self) {}

/* 002d9a20 (484B) RIDER-STATE-PAGE-SELECT:
     (cGp-0x4a9498-fresh-init-check); zero-vecs;
     for-7-elements-of-parent-0x4a4->0x48-args:
       field-0x1c: field-0x28-0x-«-・-"-la-«: field-20-0-« (“-«-1 ).
       sin-field-el (wuVar2-vu0-pipeline-vmulv-args; 
     FUN-00165420 (parent-0x4 (0x-«-«-0x-«-“-«;
u64 RiderStatePage_select_002d9a20(float param_1, u64 self) {}

/* 002d9c10 (2732B) RIDER-STATE-FULL-TICK (the core-rider-state-machine!):
     - fRam-0x4a9430-0x4a9434-0x4a9438-values (dir-check);
       fields-0x-a8-0x-ab-c-c-«-0x-«-0x-x-x-x-（-“-«-“- «- = f-FUN-IO-()-б-çó
     - (si-0x-a4-0x-185=0x-«-de-arg-«-«-“ -«-0x-0x-«-«
       (si-field-0x-f-f-f-f-la-display (per (field-0x-diff (elem-de-. (0x-arg-as-­");

  */
u64 RiderState_fullTick_002d9c10(float dt, u64 self) {}

/* 002da6c0 (310B) RIDER-STATE-SUB-MODE-MANAGER (with-per-args-version "- de
     -(por-…"

    (cambios config (parent-0x238->0x-p der bat-range-hec-kit-color
    -«-«-« -la-pos-pack (from-de-ст -self-0x-0-.de-./-la-“-”- cfvd-
    -ok-«-“-la-“-la-«-«-park-8 - (0x-0x-0x (…) */
u32 RiderSubModeManage_002da6c0(float dt, u64 self) {}

/* 002daa50 (203B) RIDER-STATE-UNCHOOSE */
void RiderState_unchoose_002daa50(u64 self) {}

/* 002daa90 (203B) RIDER-STATE-SUB-UNCHOOSE */
void RiderState_subUnchoose_002daa90(u64 self) {}

/* 002dab60 (203B) RIDER-STATE-SUB-DE-EP-POSITION-ACT */
u32 RiderSub_dePosAct_002dab60(float dt, u64 self) {}

/* 002dacc0 (203B) RIDER-STATE-CORE-ALLOC */
u32 RiderCore_alloc_002dacc0(int self, u32 p2) {}

/* ===== CP3: QuadzillaRider (0x2d8810-family) ===== */
/* 002d8810 (285B) RIDER-pipe-state-machine (per-param-2-args):
     (c-« -0x-0x-0x-“-“-“-“-“-“-“-«- «-« -4-“-вер-h-в-по-э-…

    (0x0222),'a0-commit_FUN-state-mux-“-«- tb- «с-…" (boc-» */

u64 QuadzillaRider_tick_002d8810(float dt, u64 self) {}

/* ===== CP2: rider state-machine (0x2d8740..0x2d9c10) ===== */
/* 002d8740 (116B) sprintf-name (check-fix-arg-0x268-field):
     sprintf (0x43a3a0 or 0x43a398) + FUN-0036f788-config-suffix; */
void RiderName_sprintf_002d8740(int self, u64 p2, u64 p3) {}

/* 002d87c0 (80B) config-read (0x43a3b0-tag + field 0x3d0-count): */
void RiderCfg_read_002d87c0(int self, u64 buf) {}

/* 002d8970 (164B) 0x151-flag-TAG-SENSOR (per-param_2 = bool):
     if-0 (start-mode!): field-0x151-bit-clear-0x4e0-0x4dc-elements; (de-0x238-
       0x30-bit1: field-0x270 = 1); else: set-bit-de-0x151-0x4e0/0x4dc-elements
       + field-0x270 = 0. */
void Rider0x51Eff_002d8970(int self, long param_2) {}

/* 002d8a20 (96B) LANDING-CHECK (de-field-0x4e4-idx-of-2fc-list):
     si-idx != 0xff: si-field-0x38-time-dif < DAT-0x408778-arg-idx-0x10): */
u32 RiderLanding_check_002d8a20(int self) {}

/* 002d8a80 (288B) AIR-BURST-SETUP (per-param_2-check): (0x4e0-idx-of-2fc-list):
     if-field-0x4d8 == 0 + (field-0x4d4 != 0 && elem->0x2b0 < 1.0):
       fVar2 = 1.0 + (fin); else: field-0x4d4 = 0 + fVar2 = 1 - elem->0x854-elem;
       fVar3 = elem->0x858-elem; si-ambos-vals-positivos-args-lac (0x9e4-float
         check: field-0x4d8 = 0 = fin);
     FUN-00313700 (air-setup-args + FUN-00313d50 (set-args elem-0x854/0x858-args + 
       field-0x4dc)! */
void AirBurst_setup_002d8a80(u32 vol, int self) {}

/* 002d8ba0 (688B) RIDER-STATE-MACHINE-TICK (per-param_2-dt):
   - cRam-0x461538-fresh-init-check (init-0x4a9478-0xffffffff);
   - (si-field-0x24c->0xd0 == 0-checked):
       field-0x3c4 = elem->0x87c * -0.5 + 0.5; field-0x3c8 = (elem->0x880 + 1.0) * 0.5;
       (si-field-0x4e4 != 0xff): si-elem-0x38 <= field 0x3fc-check: FUN_0024db30
         (dump-args (1) + field-0x4e4 = 0xff);
       (if-field-0x40c != 0xff && field-0x3d8 >= 1.0: field 0x40c = 0xff);
       if-0x40c == 0xff: if-field-0x4f0 == 0:
         if-0xe4-idx == 0xff:
           si-elem-0x178->0x4c == -1.0-or-elem-0x860 != 0: field 0x408 = 0;
           elif elem-0x908 == 0: field 0x408 = 3;
           elif elem-0x150->0x288 < field-0x3d0-check: field 0x408 = 1;
           else: field 0x408 = 2;
         else: field 0x408 = 4 + field-0x3fc += dt;
       else: field 0x408 = 5 + field-0x400 += dt;
       else: field 0x408 = 6;
       FUN-002d8e50 (core-setup-tick!);
       (si-bit5 de elem-0x30 + elem-0x908 != 0:
         if-field-0x5bc > 0.0: -= dt; else: field 0x5bc = 0.5f
           + (si-bit6 de elem-0x30: FUN-0024db30 (args field-0x34 + bit-1)
           + FUN-0024d690 (dump-score (int)elem-0xfc (field-0x34) + args-1);
           parent-vtable-0x150-call (args elem-0x30!)); */
void RiderState_tick_002d8ba0(float dt, u64 self) {}

/* 002d8e50 (1572B) RIDER-STATE-CORE (per-param_2-dt): função-with-. */
void RiderCore_tick_002d8e50(float dt, u64 self) {}

/* 002d9530 (216B) RIDER-STATE-SUB-TICK (per-param-lut):
   (de-“-”-“-“-“-«-«-&-«-“- 0x-a-« («-el-t- 2x-0-“-la-« -1.</
void RiderSub_tick_002d9530(float param_1, u64 self) {}

/* 002d9870 (240B) RIDER-STATE-SUB-config-load */
void RiderSub_load_002d9870(int self) {}

/* 002d9a20 (484B) RIDER-STATE-PAGE-SELECT:
     (cGp-0x4a9498-fresh-init-check); zero-vecs;
     for-7-elements-of-parent-0x4a4->0x48-args:
       field-0x1c: field-0x28-0x-«-・-"-la-«: field-20-0-« (“-«-1 ).
       sin-field-el (wuVar2-vu0-pipeline-vmulv-args; 
     FUN-00165420 (parent-0x4 (0x-«-«-0x-«-“-«;
u64 RiderStatePage_select_002d9a20(float param_1, u64 self) {}

/* 002d9c10 (2732B) RIDER-STATE-FULL-TICK (the core-rider-state-machine!):
     - fRam-0x4a9430-0x4a9434-0x4a9438-values (dir-check);
       fields-0x-a8-0x-ab-c-c-«-0x-«-0x-x-x-x-（-“-«-“- «- = f-FUN-IO-()-б-çó
     - (si-0x-a4-0x-185=0x-«-de-arg-«-«-“ -«-0x-0x-«-«
       (si-field-0x-f-f-f-f-la-display (per (field-0x-diff (elem-de-. (0x-arg-as-­");

  */
u64 RiderState_fullTick_002d9c10(float dt, u64 self) {}

/* 002da6c0 (310B) RIDER-STATE-SUB-MODE-MANAGER (with-per-args-version "- de
     -(por-…"

    (cambios config (parent-0x238->0x-p der bat-range-hec-kit-color
    -«-«-« -la-pos-pack (from-de-ст -self-0x-0-.de-./-la-“-”- cfvd-
    -ok-«-“-la-“-la-«-«-park-8 - (0x-0x-0x (…) */
u32 RiderSubModeManage_002da6c0(float dt, u64 self) {}

/* 002daa50 (203B) RIDER-STATE-UNCHOOSE */
void RiderState_unchoose_002daa50(u64 self) {}

/* 002daa90 (203B) RIDER-STATE-SUB-UNCHOOSE */
void RiderState_subUnchoose_002daa90(u64 self) {}

/* 002dab60 (203B) RIDER-STATE-SUB-DE-EP-POSITION-ACT */
u32 RiderSub_dePosAct_002dab60(float dt, u64 self) {}

/* 002dacc0 (203B) RIDER-STATE-CORE-ALLOC */
u32 RiderCore_alloc_002dacc0(int self, u32 p2) {}

/* ===== CP3: QuadzillaRider (0x2d8810-family) ===== */
/* 002d8810 (285B) RIDER-pipe-state-machine (per-param-2-args):
     (c-« -0x-0x-0x-“-“-“-“-“-“-“-«- «-« -4-“-вер-h-в-по-э-…

    (0x0222),'a0-commit_FUN-state-mux-“-«- tb- «с-…" (boc-» */

u64 QuadzillaRider_tick_002d8810(float dt, u64 self) {}

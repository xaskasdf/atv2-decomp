/* StuntObjective.cpp — curation stub (160 funcs, 5908 gen lines) */
#include "types.h"

/* ===== S1: ContainerList dup (0x2f51f0/0x2f53d0 y 0x2f9e10/0x2fa030) =====
   mismas lists dinamicas del modulo anterior pero con memtags propios:
   - 002f51f0/002f9e10 (init-cap-124B): FUN_00103ee0(cap*4, 0x43c390/0x43c7d0, 0x41),
     campos: +8 = buf, +0xc = tag, +0x10 = cap, bit0 de byte+4 = inited.
   - 002f53d0/002fa030 (grow-152B): realloc + FUN_0036c968 (memcpy) + free-old. */
u32 ContainerList_init_002f51f0(int list, int cap, u32 tag) {}
u32 ContainerList_grow_002f53d0(int list, int newCap) {}
u32 ContainerList_init_002f9e10(int list, int cap, u32 tag) {}
u32 ContainerList_grow_002fa030(int list, int newCap) {}

/* ===== S2: STUNTS-SCORE-WRITER (0x2f4260..0x2f4f10) ===== */
/* 002f4260 (660B) STUNT-LOG-SINGLE:
   - arg param_2 = -1: return 0xffffff97 (bad-input); else FUN_002f4da0 (lookup-validity
     por self + 0x9d0 table) = 0 -> 0xffffff90; else:
   - reset buf 0x24 (FUN_0036cb20); uStack-30 = param_2; param_3 = bit-flags
     (0x1 = unaff_s7_lo, bit1 = ci 0x1f-index, bits 0x10-0x1f = idx-lookup);
   - param_4 limit-check 0..100 (valor 0xffffff91 si fuera);
   - param_6 (score-multiplier? != 0): iStack-28 = param_6; si param_4 == 0:
     (solo sub-bits): (var_0x1e0 * 0x1e0 + frag*0x14 = array-of-stunts-per-car/
     stunt-offset-alloc): agregar entries: byte a30 |= 4; fA3c = -b1 / 1000 (flag
     time-scale!).
   - if 0xdfc == 0x3f: FUN_002f1380 (stunts-RESET-MAX); 0xdfc++);
   *(line + 0x9xxxx pool 0x114-stride: (ptr->0x9888-counter->0x9888): array-of'
)*(u32 *)(arg + 0x9888->0x13 = record-type:
     (line->0xc = arg-2; 0x10 = param-5; 0x14 = score; 0x18/0x1c/0x20/0x24..
     0x2c = fields-per-stats-update). */
u32 StuntLog_single_002f4260(u64 self, long p2, long p3, long p4, u32 p5, long p6) {}

/* 002f4500 (1068B) STUNT-LOG-COMBO (multi-param:">
   - param_2 == -1: 0xffffff97; no: reset + FUN_002f4da0 = 0 -> 0xffffff90;
   - (0xdf4 == 0 || param_4 == 0 || == 0x168): param_4 = -1 (no-split-timer);
   - if param_5 < 0x4000 (limit-check): 0xffffff8f;
     if param_3 < 0x65: init uStack-30 = param_2; uStack-1c = 0;
     uStack-1c = (0xdf4 == 3) (stunt-combo-time-mode!);
     param_4-bin-de-splits (<0xb4 / 0xb5 / 0x10e ranges):
       < 0xb4 y < 0x5b: (IS_24, IS_20) = (v*(0x5a-0x4)/0x5a, v); 
       elif ==1 (combo-mode): (0x4c, v*(0x4-0x5a)/0x5a, v);
       else: (v * (0x4 - 0x5b)) / 0x59;
       elif (<0xb5): (v, v) y if-combo-mode: 0x4c;
       elif (<0x10e): combo: 0x52 + (v, v*(0x10e-0x4)/0x5a); else (v, v*(0x10d-4)/59);
       else: (v, v*(0x4 - 0x10e)/0x5a);
     param-5-check (0 != -1): uStack-10 = p5 + 0x18-change-flag + iStack-14-field;
     if 0xdfc == 0x3f: FUN_002f1380 (reset-max-stunts); 0xdfc++;
     *(0x9-0x13-record type (0x15 = stunt-combo-format-type!):
       (0x9888-pool array entry*0x114-str): 0xc = arg-2; 0x10 = param-5;
       0x14/0x18/0x1c/0x20/0x24/0x28/0x2c = fields-of-per-stats+combo-idx). */
u32 StuntLog_combo_002f4500(u64 self, long p2, long p3, long p4, long p5) {}

/* 002f4930 (264B) STUNT-RESET: 0x18-buf-table (0x340 bits) x 2-pages x 0x18-slots
   clear (per stunt-info) + fields a40: = 3.0 (si bit0 a30 clear) o 0;
   reset-max si 0xdfc == 0x3f; update-count-line-record (0xb). */
u64 StuntLog_reset_002f4930(u64 self) {}

/* 002f4a40 (244B) Score-LOG-SINGLE (mini): param_3 limit-check (0..100):
   0xffffff91 (si invalid); 0xdfc-0x3f-era=max-check; 0x16-record;
   fields: 0xc = param_2, 0x10 = 0, 0x14 = param_3. */
u32 StuntLog_score_002f4a40(int self, u32 p2, long p3) {}

/* 002f4b40 (244B) STUNT-LOG-MISC: si param_3 == 0 = 0x17-rec:
     fields 0xc/0x10/0x14 = args; else: FUN_002f0150 (lookup-getter). */
u64 StuntLog_misc_002f4b40(u64 self, u32 p2, long p3) {}

/* 002f4c40 (348B) STUNT-UNDO (per-param_2): si found: clear */
u64 StuntLog_undo_002f4c40(u64 self, int p2) {}

/* 002f4da0 (88B) STUNT-CONFIG-VALIDITY (bit-pack):
     param_2 (u32) -> setup: hi-16 bits = 4/5-bit-region-index;
     (vs self->0x9d0-table (0x30-stride) lookup = 1+pos-index... pos-(-1 invalid). */
u32 StuntConfig_validity_002f4da0(int self, int idx) {}

/* 002f4ea0 (112B) STANTS-RESET-COUNT: 0x98a4 (main-list): para cada item
   en (0x16-byte-list)->0x10-count: reset fields 0x1c[idx]+0xc y +4 = 0. */
void StuntCnt_reset_002f4ea0(int self) {}

/* 002f4f10 (248B) STANTS-LOAD-CONFIG: PSXFileIO_internal_0033f510 (config-file
   load!): handle si es: field 0x98a8 = handle->0x24; FUN_0033fc70(file-close);
     per-item-loop: si elem->0xc-count > 0: FUN_0014e410 (sound-tag-wait)+ idx
     (elem->0x1)... = set (elem->4 = handle->0x130); elem->0xc = 0. */
void StuntCfg_load_002f4f10(int self) {}

/* 002f5010 (20B) CALL (via FUN_001ae660 main-list): get-list-arg-2. */
void StuntCnt_call_002f5010(int self, u64 p2) {}

/* 002f5030 (32B) CALL-VTABLE: 0x98a4->vtable 0x1c (callback). */
void StuntCnt_vcall_002f5030(int self, u64 p2) {}

/* 002f5050 (32B) list-getter de (+0x98a4)->0x1c: field 0x4): ret slot idx-arg2 */
void StuntFld_get_002f5050(int self, int p2, u32 p3) {}

/* 002f5070 (32B) setter de + 4-slot (idx-arg2). */
u32 StuntFld_set_002f5070(int self, int p2) {}

/* 002f5090 (160B) FREE-LIST (via FUN_00103e70 per item: "clear main 0x98a0"):
   si parent->0x98a0 != 0: loop list-0x10: free-buf + vtable-0x10; ptr = 0. */
void StuntTbl_free_002f5090(int self) {}

/* 002f5130 (140B) LOOKUP-NAME (sprintf via 0x405590 handle-tag):
     sprintf(numero 0x43c378);  FUN_001ae660 (main-list-self idx): (+0x98a4) ->
     load-index (auStack-80): si ret != -1: clean (sel-Field 0xc = 0);
     return (ret != -1). */
u32 StuntTag_lookup_002f5130(int self, u64 p2) {}

/* 002f51c0 (48B) mini-container-list ctor-zeros (4 ints a 0, bit0-clear). */
u64 Clst_mini_02f51c0(u64 list) {}

/* 002f5270 (124B) container-list-add (0x98a4-tag-style + grow 002f53d0). */
u32 Clst_add_002f5270(u64 list, u32 p2) {}

/* 002f52f0 (124B) remove-by-value (si pp value[0] encontr): shift al final. */
u32 Clst_removeVal_002f52f0(int *list, int p2) {}

/* 002f5370 (20B) list-get[idx-arg2]. */
u32 Clst_get_002f5370(int list, int p2) {}

/* 002f5390 (56B) list-clear: memset(0x36cb20-list + 0. */
void Clst_clear_002f5390(int *list) {}

/* ===== S3: TABLE-CURSOR-SETUP (0x002f5470..0x002f5fc0-family) =====
   002f5470 (132B) INIT-CURSOR-CONTEXT:
     fields 0x24..0x40 = 0 (sub-lists); fields 0..0xc = -1; field 0x10 = 0;
     fields 0x14/0x18/0x1c/0x20 = {2, 1, 2, 2} (defaults-click!);
     FUN_0036cb20(self + 0x64, 0, 0x4da0) = memset (main-name-store). */
u64 CursorCtx_ctor_002f5470(u64 self) {}

/* 002f5500 (128B) dtor: 8-vecs de 0x24-array (stride 4) free; 0x10 = 0; free. */
long CursorCtx_dtor_002f5500(long self, short freeFlag) {}

/* 002f58d0 (172B) CURSOR-SELECT (page-set):
     si param_3 != 0 or field 0-self!=param_2: set; field 0 = param_2; field 1 = 0;
     FUN_002f5980(auStack-80, self) = get-name-upd; si (iStack-30 == 0):
       FUN_002f5a60 (refresh-next);
     fields 0x8/0xc = 0; si (char DAT->0x298->0x7d8 != 0 && param_2 == 2):
       field 3 = 1; fields 0x14/0x18/0x1c/0x20 = {2, 1, 2, 2}; */
void CursorCtx_select_002f58d0(u64 self, int p2, long p3) {}

/* 002f5980 (96B) get-name-of-current (idx-field: argc * 2 - 4; 0x7c-stride):
     puVar1 = *(self[*self + 9] + self[1] * 4) * 0x7c + self[4] + 0xe30;
     loop copy 0x1f floats = nombre-cur. */
void CursorCtx_getName_002f5980(u32 *dst, int *self) {}

/* 002f59e0 (8B) get of +4-field. */
u32 CursorCtx_getB_002f59e0(int self) {}

/* 002f59f0 (112B) CURSOR-SET-NAME idx (linear-scan en list + field-9-base):
     idx-found = param_2 (arg) => field-1 = idx; fields 0x8/0xc = 0. */
void CursorCtx_findName_002f59f0(int *self, int p2) {}

/* 002f5a60 (140B) NEXT-IN-SCROLL: (field 1)++ / if-at-end-loopback y get-name
     update-with (auStack-80-iStack-30 list-check): fields 0x8/0xc = 0. */
void CursorCtx_next_002f5a60(u64 self) {}

/* 002f5af0 (148B) PREV-IN-SCROLL (análogo, negativo). */
void CursorCtx_prev_002f5af0(u64 self) {}

/* 002f5b90 (120B) GET-HUGE-NAME-DOUBLE (params):
     FUN_002f5980(campo de,p strings): loop de copy con stride-2 y 0x1a iters; 
     (dificient array copies de A1/b: chaar[2] vs item-2! */
void CursorCtx_getHugeName_002f5b90(u32 *dst, int idx) {}

/* 002f5c10 (8B) getter +8-field. */
u32 CursorCtx_getC_002f5c10(int self) {}

/* 002f5c20 (8B) setter +8-field (val-param_2). */
void CursorCtx_setC_002f5c20(int self, u32 p2) {}

/* 002f5c30 (84B) NEXT-SMALL: (field 8)++ / get-name; if == iStack-30:
     (field 8) = 0. */
void CursorCtx_nextS_002f5c30(u64 self) {}

/* 002f5c90 (76B) PREV-SMALL analogo. */
void CursorCtx_prevS_002f5c90(u64 self) {}

/* 002f5ce0 (60B) get-of-0xc-idx-name (d-list lookup): auStack-28 result. */
u32 CursorCtx_getIdx_002f5ce0(u64 self) {}

/* 002f5d20 (132B) FIND-BY-VALUE (loop-next-until-match o wrap-a-start). */
void CursorCtx_find 002f5d20(u64 self, long p2) {}

/* 002f5db0 (84B) elem (++(field 0xc): get-name; wrap-check). */
void CursorCtx_nextD_002f5db0(u64 self) {}

/* 002f5e10 (76B) elem-prev. */
void CursorCtx_prevD_002f5e10(u64 self) {}

/* ===== S4: UI-CURSOR-ELIGIBILITY (0x002f5e60..0x002f65e0) =====
   002f5e60 (160B) CAN-EDIT (switch de 0x65b0 (state-getter)):
     state ∈ {0,1,4,5,6,7,8,0xf}: eligib (si current-idx ∈ {6, 1, 2}): false;
       state ∈ {2,3,9,10,0xb,0xc,0xd,0xe}: no-edible;
       else (¡by-default!): field +0x14-visible-struct. */
u32 UiCursor_canEdit_002f5e60(u64 self) {}

/* 002f5f00 (100B) SET-COUNT (args > 0 check): set field 0x14 = param_2;
     clamp[2, 0x14]. */
void UiCursor_setCount_002f5f00(int self, u32 p2) {}

/* 002f5f70 (76B) COUNT-UP: (field 0x14)++ / clamp-at-0x14-loops-to-2. */
void UiCursor_countUp_002f5f70(int self) {}

/* 002f5fc0 (76B) COUNT-DOWN: (field 0x14)-- / clamp-below-2-loops-to-0x14. */
void UiCursor_countDown_002f5fc0(int self) {}

/* 002f6010 (80B) GET-CUR-ITEM-STATE (es if-else-style):
     call 002f6270 (is-in-special-mode); si 0: FUN-0x6320-check;
       ret-≠ 0: field 0x20; else: 0.  (else: field 0x1c). */
u32 UiCursor_getState_002f6010(u64 self) {}

/* 002f6060 (68B) SET-STATE-ARGS (FIELD 0x20 o 0x1c según el mode). */
void UiCursor_setState_002f6060(int self, u32 p2) {}

/* 002f60b0 (224B) STATE-INCREMENT (spec-conditions):
     mode-check + if-0x0x65b0 == 3/2: current-idx == 4: (field 0x1c)++ 
       si > 0x14 -> (field 0x1c) = 2; == 3: if == 2: -> -1 sino -> 2;
     else: (field 0x1c)++ si > 0x14 -> 2. */
void UiCursor_stateInc_002f60b0(u64 self) {}

/* 002f6190 (224B) STATE-DECREMENT analogo (con clamp invertido). */
void UiCursor_stateDec_002f6190(u64 self) {}

/* 002f6270 (172B) IS-SPECIAL-MODE (state-of-0x65b0-check): ∈ {b, a, 9, c}:
     true; ∈ {3, 2}: cur-idx ∈ {4, 3}: true; else: false. */
u32 UiCursor_isSpecial_002f6270(u64 self) {}

/* 002f6320 (148B) IS-ODD-MODE (state-of-0x65b0-check):
     == 0xc: true + 0x20 = 2; else-∈ {3, 2}: current-idx == 6: true + 0x20 = -2;
       else false. */
u32 UiCursor_isOdd_002f6320(u64 self) {}

/* 002f63c0 (224B) HAS-SCORE-FIELD (state-of-0x65b0-check):
     ∈ {0,1,4,5,6,7,8,f}: true; ∈ {3,2}: current-idx ∈ {3, 1, 0}: true; else-false.
   002f64a0 (76B): get-enum-style (2 = 3; 1/2 = 2; 0 = 2). */
u32 UiCursor_hasScore_002f63c0(u64 self) {}
u64 UiCursor_getEnum_002f64a0(void) {}

/* 002f64f0 (88B)/002f6550 (88B): set-mode-1/2 (según current-idx-set). */
void UiCursor_setMode1_002f64f0(int self) {}
void UiCursor_setMode2_002f6550(int self) {}

/* 002f65b0 (36B) GET-STATE-INDEX: *(int *)(self[*self + 9] + self[1] * 4). */
u32 UiCursor_stateOf_002f65b0(int *self) {}

/* 002f65e0 (236B) STATE→UI-INDEX-TRANSLATION (state-get de uVar1-lut):
     0->0, 1->1, 2/3->2 (field 3 = 1), 4/5->3, 6/7->5, 8->4, 9->7, 10->8,
     b->9, c->10, d->6, e/f->1. */
void UiCursor_translate_002f65e0(u64 self, u32 *p2, u32 *p3) {}

/* 002f66d0 (72B) COUNT-PLAYERS-UNLOCKED (param_2-index/page):
     loop-de-3-slots-by-idx (stride 0x33c, cell-base param_2 * 0x9b4 + +0x7c):
       count = 3-(si > 0). */
int Status_CountPlayers_002f66d0(int self, int page) {}

/* 002f6720 (36B) is-unlocked-cell-check (bool, 0x33c / 0x9b4 -strides): */
u32 Status_isUnlock_002f6720(int base, int page, int cell) {}

/* 002f6870 (100B) COPY-STATUS-CELL-DATA to (0x1884..0x1898)-region. */
void Status_copyCell_002f6870(u32 *self) {}

/* 002f68e0 (224B) DIFF-CHECKER (match-by-param_2-raw u16-data): 6-field-compare
     (y escribir si diff: de field-4-8-c-14-18-1c-20 + bVar6-catch-any-diff). */
u32 Status_diffCheck_002f68e0(int self, long p2) {}

/* 002f69c0 (428B) write-status-flags-pack (byte-0x1a11): bit-9-x-cascade-write
     (a u16 field-mask = 0xfc1f / 0xfff07fff + last-byte-0xf7-bit-flip-check). */
void Status_flagsPack_002f69c0(int self, long p2) {}

/* 002f6b70 (36B) zero-vec-init (fields 0-0x18: 7 u32 = 0). */
u64 StatusVec_zero_002f6b70(u64 self) {}

/* 002f6ba0 (108B) STATUS-VEC-DTOR (si +4: free). */
long StatusVec_dtor_002f6ba0(long self, short freeFlag) {}

/* ===== S5: STANTS-TRACK-SELECT (0x002f6c10..0x002f7850) ===== */
/* 002f6c10 (8B ...stubbed): TRACKS-CONFIG-load (0x124-stride elems x 4 sub-
     arrays-de-0x40-fields-de cada uno (0x8/0x40-c-0x100-counts/0x104-row-0x1c/
     0x114-subfield); con- the fun (0x43c460/0x43c478/20-20-frac-table);
     per-item: FUN_00103ee0-count-y-counts-0x124-stride-alloc (tag-0x3c9). */
void TracksCfg_load_002f6c10(u64 self, int p2) {}

/* 002f6c20 (52B)/002f6c60 (52B) TRACK-SELECT-UP/DOWN (idx-param_2-per-sel-of-0x2:
     (field 2+targets) += 1 (wrap-a-0-o-count-1). */
void TracksSel_up_002f6c20(int *self, int p2) {}
void TracksSel_down_002f6c60(int *self, int p2) {}

/* 002f6ca0 (80B) copy-of-0x124-buf (dest from self, per p2-p3-idx-param):
     puVar2 = (target-0x4 + param_3-idx * 0x124): copy-0x49-uint32s. */
void TracksCfg_copyEntry_002f6ca0(u32 *dst, int src, int p3) {}

/* 002f6cf0 (24B) SET-VALUE (arg param_3 vs idx-of-0x8): write + return-diff. */
int TracksCfg_setValue_002f6cf0(int self, int p2, int p3) {}

/* 002f6d10 (56B)/002f6d50 (32B) LAST-TWO/BELASTED-SELECT (per-param_2): checks
     of count-0-x (0x19-y match-check). */
u32 TracksCfg_whichLast2_002f6d10(int *self, int p2) {}
u32 TracksCfg_isLast_002f6d50(int *self, int p2) {}

/* 002f6d70 (16B) get-of-0x8-slot: (idx-param_2). */
u32 TracksCfg_getVal_002f6d70(int param_1, int p2) {}

/* 002f6d80 (80B) FIND-BY-CHAR (idx-of-param_2-in-list-0x104): si-match:
     return-idx-i; else-return -1. */
int TracksCfg_findChar_002f6d80(int *self, char p2) {}

/* 002f70c0 (512B) TRACKS-TEXTURE-LOAD: sprintf-based + FUN_001d2b10 (texture-id
     register) + (strip ".ext-en frem-last-'.')"); loop de 0x124-stride-per-item
     (0xc0-field); la texture-id + vtable-0x1c-call;
     fields-0x118/0x11c/0x120: texture-ids (0x43c520/0x43c540/0x43c560 tag-args);
     luego MaterialStringTable_internal_001d28f0 + FUN_001d2e20 (release-tables);
     (fields-table de DAT_00408398/0x408398 de main-config fiscal! */
void TracksTex_load_002f70c0(int *self) {}

/* 002f72c0 (136B) TRACKS-TEXTURE-UNLOAD (loop of FUN_001d2c00 x 2 + (0x120=
     0x118 release-tables).id). */
void TracksTex_unload_002f72c0(int *self) {}

/* 002f7350 (52B) STANTT-RESULT-PERSIST (del 0x18-field-list, args 4-strings):
     field-0x18-persist-resolve (0x18a4..0x18b0-fields: 4-write-copies). */
void StantPersist_002f7350(int self) {}

/* 002f7390 (52B) STANTT-RESULT-RELOAD (análogo inverso). */
void StantReload_002f7390(int self) {}

/* 002f73d0 (72B) is-tracked-class-check (idx-param_2-of-0x8): == 8 / in
     {9, a} / == 0xb: 1 (i.e., tracked-class); else 0. */
u32 StantIsTracked_002f73d0(int self, int p2) {}

/* 002f7420 (220B) STANT-TIMER-DATA-RESET: per-of-4-entries-de-0x68:
     fields de (0-0x3c): 7/1/x-e-8/9/b...0x14-fields (per-item = 0);
     0x15 = 1 (enabled!);
     fields (0x1a4..0x210): 0; fields 0x1a0-0x1bc: 0. */
u64 StantTimers_reset_002f7420(u64 self) {}

/* 002f7500 (164B) DTOR: FUN_002f82c0 + free-0x1c8-fields x 7 + 0x1a0 = 0 + free. */
long StantTimers_dtor_002f7500(long self, short freeFlag) {}

/* 002f75b0 (8B) get-of-0x54-field-tabla-idx-de-perm. */
void StantTimers_getField_002f75b0(int self, u32 p2) {}

/* 002f75b0-second-fun (campo-2 (param_2) tests de param_3 / 0x1c ит-matches:
     (checked-field-start-offsets 0x8＋-0x10/14): 0x4-of-2 params (arg-2 = sub-
     base): fields-0x4+-0x10 = args) */
/* 002f75c0 (100B) TRACKS-SELECTION-UP (param_2/page-0x68-class + param_3-cell):
     (found idx-0x38 = 1 + 0x1c-idx += 1 (clamp-per-0x1c0-count-utils). */
void TracksSel_pageUp_002f75c0(int self, int p2, int p3) {}

/* 002f7630 (100B) TRACKS-SEL DOWN (misma estilo-invertido). */
void TracksSel_pageDown_002f7630(int self, int p2, int p3) {}

/* 002f76a0 (64B) TRACKS-SEL SET-ITEM (mod param_4): set field 0x38 = 1 +
     field 0x1c = param_4 (if-not-same). */
void TracksSel_setItem_002f76a0(int self, int p2, int p3, int p4) {}

/* 002f76e0 (124B) TRACKS-SEL copy-0xd8-entry buf (0x1b-words copy of, + p2-entry
     *0xd8): args (dst, src-tracks, entry, page). */
void TracksSel_copySel_002f76e0(u32 *dst, int entry, int page, int idx) {}

/* 002f7760 (40B) get-of-0x1c-field-of-0x68-page. */
u32 TracksSel_getCur_002f7760(int self, int p2, int p3) {}

/* 002f7790 (40B) get-of-cells (0x68-page-idx*4). */
u32 TracksSel_getCell_002f7790(int self, int p2, int p3) {}

/* 002f77c0 (40B) get-of-0x38-field (selection-dirty-flag!). */
u32 TracksSel_getDirty_002f77c0(int self, int p2, int p3) {}

/* 002f77f0 (40B) clear-of-0x38-field (unstain-flag). */
void TracksSel_clearDirty_002f77f0(int self, int p2, int p3) {}

/* 002f7820 (48B) toggle-0x54-field (field-mod-xor-1): xor-contrasting-flag! */
void TracksSel_toggleVis_002f7820(int self, int p2) {}

/* 002f7850 (32B) get-of-0x54-field (cell-visibility-check). */
u32 TracksSel_vertItem_002f7850(int self, int p2) {}

/* ===== S6: STANT-CONFIG-TYPES-EACT (0x002f82c0..0x002f8600) =====
   002f82c0 (208B) TEXTURE-RELEASE-ALL: per-0x7-pages: loop-of-0x1c4-counts (+ de
     (count de una entry 0x1c0-count): FUN_001d2c00 x2 (release-tex-field-0x1a4-array);
   si 0x1a4-array != 0: FUN-1.03f20-free. */
void TracksAllTex_unload_002f82c0(int self) {}

/* 002f8390 (180B) STANTS-RESULTS-PERSIST (for-pag 4 entries): write-field
     (0x1a0-struct (parent->0x1924-field + parent-0x18b4..0x18cc) - fields-per-
     entry de 0x54/0x1c/0x20/0x24/0x28/0x2c/0x30/0x34-0x18b4'''
void TracksSetPersist_002f8390(int self) {}

/* 002f8450 (180B) STANTS-RESULTS-RELOAD (análogo inverso). */
void TracksSetReload_002f8450(int self) {}

/* 002f8510 (228B) is-select-tracked-page (arg-param_2-page + param_3-cell):
     params: cell ∈ {1, 6, 5}: idx-field-0x1c ∈ {0x12, 13/14, 0x15}: output 1;
     else-if cell == 0: field ∈ {13, 14/15, 0x16}: 1. */
u32 TracksIsTracked_002f8510(int self, int page, int cell) {}

/* 002f8600 (72B) is-last (field 0x1c == 0x1c0-count-de-page-1): */
u32 TracksSetIsLast_002f8600(int self, int page, int cell) {}

/* 002f8650 (360B) MATH-FUN-VU (rainfloat in_vf0/vf0-if-0x📌); patterns of
   (+cRam0046156c + 0x39500d01-la-double-deil en 0x39a etc): VU-pipeline-engine:
     lqc2 / vmaxbc (v0-bits pack) + vmul + vmadd-analogo ($-ENSAME-raw); sino
     (por-var-chandez de cRam-0x461570-first-check): loop-de-setting (abs(-);
     ret)AuStack-con $-ENS calculations */
void RainbowFloat_math_002f8650(u32 param_1, u8 (*p2)[16], u8 (*p3)[16], u8 (*p4)[16]) {}

/* ===== S7: PLAY-SOUNDCONFIG-TABLE (0x87c0..0x8a80) + play/jukebox-fams ===== */
/* 002f87c0 (188B) JUKEBOX-Wrapper-ctor (vtable 0x45f390):
     base-00105b30; init-lists: 0x30/0x48 (ContainerList-internal-00151d90-with
     1, 0x10); fields: 0x44 = 0, 0x5c = 0, 0x70...0 (varios cap-fields), 0x64-
     fields-8-0x78 = 0. */
int Jukebox_ctor_002f87c0(ContainerList *self) {}

/* 002f8880 (148B) JUKEBOX-dtor: Jukebox_internal_002f93a0 (release) + 0xa96a0 = 0
     + free-of-0x50/0x38 + FUN_00105c10-base + free. */
long Jukebox_dtor_002f8880(ContainerList *self, short freeFlag) {}

/* 002f8920 (20B) JUKE-CONFIG-BOOST: field-0x78 = param_2; iRam004a96a0 = self
     (un-global-cookie!); return self. */
u64 Jukebox_setupCookie_002f8920(u64 self, u32 p2) {}

/* 002f8940 (144B) Jukebox-Remove-Track (arg param_2): if-list-0x5c-elem->0x14
     bit0: FUN_002f9f90 (remove-by-idx) + clear-bit!; field-0x60 = 0; item->0x44-
     vtable-0x94-call-with-args (self + 0x30) = render-list! */
void Juxe_removeTrack_002f8940(int self, int p2) {}

/* 002f89d0 (144B) Jukebox-ADD-TIRAR (remove-bit-analog): FUN_00151e10 (add-idx)
     + set-bit0 del item-0x14; field 0x60 = 0; item-0x44-vtable-0x94-call. */
void Juxe_addTrack_002f89d0(int self, int p2) {}

/* 002f8a60 (24B) get-field-0x4-of-entry (param_2-idx). */
u32 Juxe_getField4_002f8a60(int self, int p2) {}

/* 002f8a80 (40B) get-field-0x74-list by-entry-0x8-field-idx. */
u32 Juxe_getByField8_002f8a80(int self, int p2) {}

/* 002f9540 (180B) FIND-TRACK-BY (param_1): loop-of-0x30-list-de-items:
     vtable-0xa4-get-name (field-0x44) + FUN_0036f8b8 (strcmp) ==
     0: return-idx; else-end: return -1. */
int Juxe_findTrack_002f9540(int self) {}

/* 002f9600 (392B) SELECTION-AND-ACT (args: param_2 = dir, param_3 = play!):
     field-0x60-cursor-cyc (param_2 == 0: prev; else: next) + luego:
     si-param_3 == 0: switch (vtable-field-0x44):
       1/5: vtable-0x80 (play-track!) (args selected, 1);
       2/6: vtable-0xa8;    3: vtable-0x84;    4: vtable-0x88;
     sino: vtable-0x8c (stop!); con-args-0. */
void Juxe_selectAct_002f9600(int self, long p2, long p3) {}

/* 002f9790 (116B) SELECT-PLAY-SMALL (vtable-0x80/0xa8-call:
   args-param_2-dir). */
void Juxe_selectPlaySm_002f9790(int self, long p2) {}

/* 002f9810 (80B) AUTO-SELECT-TRACK: vtable-0x9c-call (get-current!): si
     result: FUN_002f9540 (find-atv-idx) - si != -1: field 0x60 = idx. */
void Juxe_autoSelect_002f9810(u64 self) {}

/* 002f9860 (60B) GET-CUR-TRACK (via 00151fe0 + 0x5c-list-item-field-4). */
u32 Juxe_getCurField_002f9860(int self) {}

/* 002f98a0 (112B) MINI-SOUND-CTX-ctor (entry + 3 u32-fields-0x14/0x18/0x1c)
     default-fun (init 002f9e10 capacity-0x10); field-0x10 = alloc-0x124. */
int SoundCtx_ctor_002f98a0(int self, u32 p2, u32 p3, u32 p4) {}

/* 002f9910 (184B) SOUND-CTX dtor: loop § (si-entry: FUN_002f9f70 + 0x38-next +
     (piVar2-7->6->release-handle con 00151300, *uVar1 = 0); FUN_00103e70 (entry);
     si-2: free-0x8-base + free-main. */
long SoundCtx_dtor_002f9910(long self, short freeFlag) {}

/* 002f9b00 (148B) SOUND-VOLUME-SET-ALL: por-entry: vtable-0x38 (1-main) +
     vtable-0x1c-call (0) + field-0x4-list (0) (nod-mode!): */
void SoundCfg_volAll_002f9b00(u64 self) {}

/* 002f9ba0 (128B) SOUND-VOLUME-SETTER (paired-vtable-0x48-call-with-args
     (100, (int)(idle-0x1 * 1000.0), 0) + field-0x4-list (1)); */
void SoundCfg_volSet_002f9ba0(float param_1, u64 p2, u64 p3) {}

/* 002f9c20 (124B) SOUND-UNVOL (análogo con args 1/false (bit-0). */
void SoundCfg_unvol_002f9c20(float param_1, u64 p2, u64 p3) {}

/* 002f9ca0 (116B) SOUND-RESET-STAT: per-entry: vtable-0x20-call (0) + clear-bit. */
void SoundCfg_resetStat_002f9ca0(u64 self) {}

/* 002f9d20 (188B) SOUND-SWITCH (set + arg-params-speaker-enable):

             PER-ENTRY: FUN_002ac5b0 (list-check): si-fld-0x4 == 0:
        si-found: FUN-002f9ba0 (set-vol); else-si-fld == 1: FUN-002f9c20 (un-vol). */
void SoundCfg_volSwitch_002f9d20(u32 vol, u64 p2, u64 p3) {}

/* 002f9de0 (48B) mini-clst-list-zero (4-int-4-varios). */
u64 SoundList_miniZero_002f9de0(u64 list) {}

/* 002f9e90 (124B) list-add (helper-de-002fa030-multi). */
u32 SoundList_add_002f9e90(u64 list, u32 p2) {}

/* 002f9f10 (92B) list-remove-at (shift-del-elem-param_2-idx). */
u32 SoundList_removeAt_002f9f10(int *list, int p2) {}

/* 002f9f70 (20B) list-get (idx-param_2). */
u32 SoundList_get_002f9f70(int list, int p2) {}

/* 002f9f90 (156B) list-remove-by-value (shift-delega-n-value-param_2-idx). */
u32 SoundList_removeVal_002f9f90(int *list, int p2) {}

/* ===== S8: LEVEL-STRUCTURES-TRACK-SELECT (0x002fa220..0x002fbe30) ===== */
/* 002fa220 (180B) OBJECTIVE-PAGE-ctor sub (vtable 0x45f5f0):
     fields 0x30 = -1, 0x38/0x34 = 0, 0x5c = 0, 0xa0 = 0, 0x60-vec-from-0x43c7e0;
     fields 0x3c/0x40/0x44/0x48/0x4c/0x50/0x54/0x58 = 0 (8). */
int PageObj_ctorSub_002fa220(int self) {}

/* 002fa2e0 (124B) dtor: si field 0x38: QuadzillaScene_internal_0020c4c0 (ly
     free-scene!); FUN-00105c10-base + free. */
long PageObj_dtor_002fa2e0(long self, short freeFlag) {}

/* 002fa360 (96B) CREATE-SETUP (arg 4): 0x34-field-setvtable (param_4);
     QuadzillaObjectives_internal_002fa3c0 - config loader; vtable 0x8c-call
     (args self, p2, p3); FUN-00106230-base. */
void PageObj_setup_002fa360(u64 self, u64 p2, u64 p3, u32 p4) {}

/* 002fa5a0 (160B) READ-PARSE (format):
     FUN-00141ca0 (fld-0x60-vec 0x43c880, 0x40) = amiga-read-vec;
     read 0x43c890-string: parent->obj-vtable-0xa0-call (arg-string):
       si-ret-valid: obj-vtable-0xa4 + 0xe8 (final-setup-tick!). */
void PageObj_readParse_002fa5a0(int self, u64 p2, u64 p3) {}

/* 002fa650 (8B) NO-OP (empty!.void-arg-free). */
void PageObj_nop_002fa650(void) {}

/* 002fa660 (8B) NO-OP (empty!.void-free. */
void PageObj_nopB_002fa660(void) {}

/* 002fa680 (40B) PAUSE-SET-AMIGA-ITEM (una parent-table):
     si field 0x38 != 0: *(int *)(parent->0x3c->0x348) = field 0x38-bind)
     vtable-0x20-call. */
void PageObj_pauseBind_002fa680(int self) {}

/* 002fa6b0 (16B) PARENT-VTABLE-0x18-call (fire-event...). */
void PageObj_eventFire_002fa6b0(int self) {}

/* 002fa6c0 (32B) TICK-RESET (fields 0x4c....0x5c = 0 + state 0xa4 = 2). */
void PageObj_tickReset_002fa6c0(int self) {}

/* 002fa6f0 (112B) PAGE-ELEMENT-RELEASE: per-set-of-4 (parent->0x3c->0x174 list):
     element->vtable-0x2c+8 call (arg-0). */
void PageObj_releaseElements_002fa6f0(int self) {}

/* 002fa760 (116B) RESULTS/SUMMARY-PAGE ctor (vtable 0x45f550): base + fields
     (0x30/0xa8/0xac/0xbc/x-c0/0xc4/200/0xc/read 0xcc/0xd0/0xd4/0xd8/0xdc/0xac =
     0)... (15 fields!). */
u64 PageSummary_ctor_002fa760(u64 self) {}

/* 002fa7e0 (96B) dtor: vtable 0x45f550 + base-002fa2e0 + free. */
long PageSummary_dtor_002fa7e0(long self, short freeFlag) {}

/* 002fa840 (372B) CREATE:
     read-p2-field-0x43c8a0 (1000!, field 0xc4-count); 0x43c8c0 (100, 2-args);
     0x43c8e0 (0-aninner-count); 0x43c890 (string) + uppercase-loop:
       (si '(0x60) < ch < (0x7b)': ch -= 0x20 (upper!));
     strcmp 0x43c8f8: field 0xe0 = si-match 1 sino 0;
     field 0xc0 = field 0xa8; 002fa360-setup; re-write fields 0xd8/0xdc-del-item-0x3c8/0x3d0. */
void PageSummary_create_002fa840(u64 self, u64 p2, u64 p3, u64 p4) {}

/* 002fa9c0 (68B) TICK-RESET + (vtable 0x88 y 0x20) + 002fa680. */
void PageSummary_reset_002fa9c0(u64 self) {}

/* 002faa10 (292B) TICK (items-up-way):
     current-0xcc + 0xa8-check de parent-0xd8-0x30-count:  per-item-loop de 0xd8:
       si-entry-ppiVar1-0 == 1: ppiVar1-0x6f-vtable-0x1c-call (reshow-item!);
     caso stessa-lista de parent 0xdc: vtable-0x18-call (per-entry-tick);
     vtable-0x18 + FUN-002fa6b0 (event!) */
void PageSummary_tick_002faa10(u64 self) {}

/* 002fab40 (792B) PAUSE-GROUP-ELEMENT (per-param_2 (player-idx-arg)):
     field-(self + alarm-0x4 + param_2-0x4): (0xac-count)++;
     el-vtable-record-of-MAIN-0x104-0x1-field-patch: cvar-per-checks...
     0xc4-score += value... 
     parent-0x34-0x40-0x34-element-floats (per-para):
       parent->0x30-0x104 += *(int *)(self + 0xc4) (score-add!);
       (si-parent->0x298-0*********!=1:
         FUN_0024df00 (score_check (0xc8-field float-calc 0x200-args + 30));
       field 0xc0---: 0x1c de parent (tras-de-1-type-of-key!);
       obj-0x1dc-vtable-0x1c (0-clear-item);
       per-other-4-of-parent-0xc0-fields (0x88/0x184/0x194): ret-void-item-check;
         si 0x88 != 0: param-display (args: 0x3f800000 + idx uVar4 8/7-state);
         si 0x184/0x194: vtable-0x2c+8-call (0-clear-item);
       bUno-per-0x1a4/0x270-fields (4x): vtable-0x2c+8 (clear);
         si 0xa8-item: FUN-002e78d0 (set-artistic);
     vtable-0x9c-call (update-self!);
     if field 0xc0 == 0 (LAST-PLAYER!):
       loop-of-4-of-parent-0xc0-0x88-item-args (display 10/9-state);
       for cada uno de 4-players:
         (self +步伐-idx-0x4c = (0xac > 0)! (playing-status-flag!);
         (check self-0xac == self-0xbc-MAX-score-check): field-0x4c = 1 +
           if-parent-state 0xa4 == 2: state = 0; elif == 0: = 1 (fade-out!); 
       si-parent-0x84 == 1: field 0xa0 = 1;
       field 0x5c = 1; parent-vtable-0x13c-call (all-done-refresh-tick!) */
void PagePlayer_leaveElement_002fab40(u64 self, int p2, u64 p3, u64 p4) {}

/* 002fae60 (572B) START-GAME-MODE (elements of-player-entry-and-callback):
     reset-fields: (0xac/b0/b4/b8/c0/d4/bc-byte-SET); c0 = 0xa8;
     clear de parent-0xd8 (player-list): iterando-de-idx-0xcc-encuentra-entry,
     pronest-apar-0x6f: vtable-0x24-call;
     (parent-0xdc-list): element-vtable-0x20 + bit-clear de 0x2ec-0x10 (0xef);
       per-element-loop-of-parent-0x34->0x40->0x88-counts:  FUN_00172440 + 
         state-check-per-element (if (DAT->0x298->0x7d8 != 0 && (!element-when)).
     FUN-002fa6c0 (reset-state). */
void PagePlayer_startGame_002fae60(u64 self) {}

/* 002fb0a0 (396B) PLAYER-JUDGE-STATS (score)... (per-param_3-check):

     (parent->0xd0-idx + 0xa8-count-limit-of-parent->0xdc-0x30-set-stock):
       y-no-of-bits-1-in-a-score-table (via MAP-of-8-0x984-0x980-0x97c-0x18c-
       0x168-0x16c-0x170-0x174-info-fields): FUN-001723e0 (STATS-SET!);
     если-только-sun-ready (parent->0x34->0x40->0x88 count-of-DOMCurrent):
       si count-players-with-bit-0 < 2: parent-vtable-0x13c-call;
     return 1. */
u32 PagePlayer_statsEnd_002fb0a0(int self, u64 p2, int *p3) {}

/* 002fb380 (388B) FINAL-RESULTS-PACK (each-frames-clock-table):
     Fun-0036dd98 (copy-4-field-bits) + FUN-002fa6f0 (release-elements); */
void PageFinal_packResults_002fb380(u64 self) {}

/* 002fb510 (76B) SIMPLE-GROUP-ctor (vtable-0x45f4b0):
     002fa220-base + (fields 0xa8/0x30-1-0xac/0xb0/0xb4 = 0). */
u64 PageSimple_ctor_002fb510(u64 self) {}

/* 002fb720 (560B) PER-FRAME-OBJECTIVE (score-disp-play):
     base-of-parent-0x34-0x13c == 0-field - c (field 0x138 > 0-check);

         (parent-0x34-0x13c == 0): field 0xb0-idx (per-param_2-0x41-field-float);
         loop-items (0xa8-floats-list 0x43c900-sprintf): ret = -1-self:

             (si 0x4c-list): FUN_002e2cf0 (score-display-call, args 4.0/-1.0, 
               parent-0x4c, msg, param_2, 0, -1);
     else: FUN-002fa660 (no-op reset-state); */
void PageObjective_scoreDisp_002fb720(u64 self, u64 p2) {}

/* 002fbbb0 (172B) FINAL-RESULTS-CHECK (of-field-0x1e0-list-of-players): pack */
void PageFinal_checkResults_002fbbb0(u64 self) {}

/* 002fbc70 (204B) STANTS-TRACK-COMBO-ctor (vtable-0x45f410):
     base-002fa220 + init-fields: per-0x4-0x6c-stride-entries:
       fields 0xa8 = 0, 0x110 = 0, 0xac/b0/b4/b8/bc/c0/c4/200 = 0 (x8!);
     fields-0x258-combined-ranges = 0... (0x30 = 0 (count-mode)!). */
u64 PageStuntCombo_ctor_002fbc70(u64 self) {}

/* 002fbf80 (208B) SEQUENCE-CHECKER (per-param_2):
     (param_1 + *param_2 * 0x6c-idx-struct);
     per-0x44-elements-de-list 0xa8-count-of-param_2-0x3e-chained-list:

         prev-buf-check (vtable-0x24-cursor-table-0x24-of-param_2-0x3e-chained):
         unknown-match-not-found: return 1;
       luego-field-0x110-count <= iVar4 (chains-found-y-not-yet Done!): break;
     return 0. */
u32 TrackCombo_checkSeq_002fbf80(int self, int *p2) {}

/* 002fc050 (540B) ADD-COMBO-TIME (per-param_2-check):
     if param_4 != 0 + parent->0x3e-0x24 != 0:
       si 002fbf80 (sequence-check) == 0: FUN-002e2cf0 (display-sound-0x3fc00000, 
         -1.0, parent-0x4c, 0x43c930, *param_2, 0, -1);
       else: item-chain-update (de-0x3e-0x24-del-param_2-chained-list):
         per-0x19-count-elements: list-0xac-set (de-param_2-0x4-field-chained +
         *piVar4-internal-count (0x110-idx));
         field-0x110-count = *piVar5;
         field-0x25c-max-count-tra ++;
         vtable-0x9c-call; 
         item (0x200-idx): field-0x500-0x2c-8-call (clear-display!);
         si-field-0x258-c <= *piVar5 (COUNT-CAP!):
           param-display-field-0x3c-0x5c-0x4c (clear-args!); state-0xa4 = 0;
           si-parent->0x84 == 1: field 0xa0 = 1;
           parent-vtable-0x13c-call (all-done-re-fire!);
     else-FUN-002fa650 (no-op); */
void TrackCombo_addTime_002fc050(u32 param_1, u64 p2, u64 p3, long p4) {}

/* 002f8ab0 (2284B) JUKEBOX-CONFIG-PARSER:
     FUN-001412c0 + Parameterblocks_internal_00141630(buf, param_2, 0);
     FUN-00141810 (0x43c688); FUN-001421b0 (0x43c690->field 0x64-count);
     alloc (0x64-0x124-stride elem, tag 0x104): 0x5c = arr;
     (si-stack-4 != 0): FUN-00141810 (0x43c6b8): 0x6c = count;
     alloc (0x6c-x-4-largot, tag 0x10b): 0x74 = arr (artist-names-pool);
     per-0x6c-entries: sprintf ("Artist %d") + name-alloc (0x43c6d0) +
       FUN-00142150 (0x43c6e0) = read-string + FUN_0036fb98 (strlen) +
       alloc (0x10f-tag) + FUN-0036fa00-copy.
     igual con 0x68 (titulo-pool-0x70/0x115).
     per-0x64-id-bank: alloc-0x18 (tag-0x11f); sprintf 0x43c708 (Track%d) +
       FUN-00142150 (0x43c710 = artist-name) + strlen + alloc-0x125/tag +
       FUN-0036fa00-copy; similar (0x43c720-title);
     per-item-field-0x8 (artist-idx-as-referenciacol index):
       si-iStack-4 == 0: FUN-00142150 (0x43c728) = 0x43c6e0-read:
         si-0x74 == 0: alloc-4-0x132 + FUN-0036fa00-copy + 0x6c++;
         else-linear-scan-name-of-0x6c-names (FUN-0036f8b8): si-match:
           field-0x8 = idx; sino: realloc-0x74 (tag-0x146) + add-name + 0x6c++;
       si-iStack-4 != 0: FUN-001421b0 (0x43c728, 1) = read-idx straight;
       field-0x14-bit-1-set-spans (0x43c738);
     last-per-item: FUN-00151e10 (add-idx-de 0x48-list)!
     late-0x90-alloc (tag-0x187) + FUN-0014f0a0(0xc0-player) = field 0x44 (music!):
       FUN-00105fa0 (parent-vtable-call-0xc8 ...). */
u32 Juxe_configParse_002f8ab0(u64 self, u64 param_2) {}

/* 002f93a0 (404B) JUKEBOX-RELEASE (track-lists-free):
     for-0x64: release-artist-name + title + entry; release-0x5c-main;
     for-0x68: release-0x70-elems, y-0x74 de-0x6c (artist-names + album-titles);
     Elk 0x30/0x48-list-clear + fields 0x5c/0x70/0x74/0x6c/0x68/0x64 = 0. */
void Juxe_release_002f93a0(int self) {}

/* 002f99d0 (304B) PLAY-TRACK-PRODUCER (with-0x81-vtable-init):
     FUN-00103e30-alloc 8 (tag-0x21c) + 0x1d0 (tag-0x21d) + DEFUN-0014dfd0
       (parent-pool-0xc0-init-args-self-5c-64-list) = handle;
     *piVar4 = handle; vtable-0x18-call (args param_2, mode(0x81/0xc1), 3, 0, 0);
       sino-valid: vtable-0x8-free + 00103e70-entry-free; return -1;
     sino: vtable-0x2c-call (set-loop-0), field-0x4 = 0;
       FUN-002f9e90 (add-track-idx-to-playlist): ret si-OK = (self-0x5c-count-1);
     return-idx-al-playlist. */
int Juxe_addPlayTrack_002f99d0(u64 self, u64 param_2, long arg3) {}

/* ===== S9: STANTS-PAGE-NOTALIZE ??? 0x002fb560..0x002fbe30 ===== */
/* 002fb560 (124B) SIMPLE-CONFIG-DTOR (vtable-0x45f4b0):
     release-0x238-tag de field 0xa8!! + base-002fa2e0 + free. */
long PageSimple_dtor_002fb560(long self, short freeFlag) {}

/* 002fb5e0 (320B) SIMPLE-CONFIG-CREATE:
     si DAT->0x2b4 != 0: FUN-0021f5a0 (mode-setup);
     copy-de-DAT-0x298-fields-args (0xe84-buf x 0x188c-player-offset + 0x1a-
       copy-2-stride):
     field 0xac = aiStack-d0[1] (count);
     alloc-0x1a-0x249-tag (field 0xa8 = array-de-floats!);
     per-entry: *pfVar2 = (float)*piVar3; 
     luego 002fa360-base-create. */
void PageSimple_create_002fb5e0(u64 self, u64 p2, u64 p3, u64 p4) {}

/* 002fbd40 (240B) TRACK-COMBO-DTOR (vtable-0x45f410):
     per-0x4-0x6c-stride-entries: free-field-0x110 (tag-0x2d9) y 0xac-array
       (0x19-elems, tag-0x2dd);
     base-002fa2e0 + free. */
long TrackCombo_dtor_002fbd40(long self, short freeFlag) {}

/* 002fbe30 (324B) TRACK-COMBO-CREATE: FUN-001421b0 (0x43c918, 10-args) =
     field-0x258-count-ofcljs;
     per-0x4-0x6c-entries: alloc-(field-0x110) + zero-args + set-up (field-0x1c-0x2d9-
       and-0x2f2-tag-field-0xac-array-per-0x19);
     luego 002fa360-base-create. */
void TrackCombo_create_002fbe30(u64 self, u64 p2, u64 p3, u64 p4) {}

/* ===== S10: UI-Info-page (0x002f5580-family) ===== */
/* 002f5580 (836B) LUT-FORMAT-FIELDS-CREATOR (static-tables):
     setup-shared tables (from-0x40789-0x408950 arrays):
       per-0x8-entries: switch-(iVar2): alloc-sizes (0x24/7/2/4/8/1/1/8) +
         FUN-0036c968 (memcpy) - (field-0x44 = size, field-0x24 = data-ptr)
         de-selected-pieces-vtable-0x1c-args (field 0x24 + DAT-0x408368). */
void UIInfo_lutCreate_002f5580(int self, u32 p2) {}

/* 002f6750 (280B) UIINFO-PERSIST (save-data-check): write-status-fields + lists */
void UIInfo_persist_002f6750(u64 self) {}

/* 002f6dd0 (748B) TRACKS-CFG-load (0x124-stride per-page main-config reload) */
void TracksTextureTable_load_002f6dd0(u64 self) {}

/* 002f7870 (1356B) TRACKS-SELECTION-table-loader (0x124-entries) */
void TracksSel_loadTable_002f7870(int self) {}

/* 002f7dc0 (1276B) TRACKS-load + full-texture-alloc-frame (multipart!) */
void TracksFull_load_002f7dc0(int self) {}

/* ===== S11: Rainbow-PS2-snd (0x002f4e00) ===== */
/* 002f4e00 (160B) SND-RESOURCE-SETUP:
     si-field 0x98a4 != 0: vtable-0x8-call (release-prev!);
     FUN-00103e30 (0x28, 0x43c2f0, tag-0xd00) = alloc-parent;
     si-ok: FUN-001ae000 (init-handle<void-arg) = result;
     field 0x98a4 = init; vtable-0x18-call (args param_2). */
void RainbowSnd_setup_002f4e00(int self, u64 p2) {}

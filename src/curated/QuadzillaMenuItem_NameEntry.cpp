/* QuadzillaMenuItem_NameEntry.cpp — curation stub (134 funcs, 5996 gen lines)
   modulo: name-entry UI page de Quadzilla (typing entry + overflow UI) */
#include "types.h"

/* ===== SECCION A: ContainerList helpers (0x2c8f30..0x2c9a60 + idx-funs) =====
   patrón base de LISTS dinamicas (6 copias casi identicas, todas de 124/152B):
   - 002c8f30/2c90a0/2c91f0/2c9390/2c95b0 = push-capacity-init:
       FUN_00103ee0(cap * 4, 0x439060, tag 0x41) = alloc growable
       list+8 = buf; list+0xc = memtag; list+0x10 = cap; bit0 de byte+4 (|1) = "inited"
   - 002c97e0/2c9880/2c9920/2c99c0/2c9a60 = capacity-grow (si new>cap):
       realloc via FUN_00103ee0 (tag 0x4d) + FUN_0036c968 (memcpy) + free viejo
   - getters de 20B: 002c9030/2c91a0/2c9340/2c9560/2c96b0 (return list->buf[idx])
   - ctor-zeros de 48B: 002c8f00/2c91c0/2c9360/2c9580 (4 ints a 0, bit0 de byte+4 off)
   - add helpers de 124B: 002c8fb0/2c9120/2c9630/2c9410 (grow check + push-back)
   - "add if not present" de 196B: 002c9270/2c9490/2c9710 (linear-scan; push si no dup)
   - clear: 002c96d0 (FUN_0036cb20 = memset 0 del buf, *list = 0)
   - 002c9b00 (160B) = random-index-uniforme-con-anti-repeat
   - 002c9ba0 (168B) = play-sound-per-list (loop get + PSXAudio 0014de60)
   - 002c9c50 (108B) = pop-all-sound-handles (00151b90 + 00151300-consume)

/* ===== SECCION B: page base-vtables (002bf790, 002c0690, 002c07d0, 002c0830) ===== */
/* 002bf790 (404B) PAGE-REFRESH:
     for i < 0x8c: addr = FUN_002c9340(items, i) -> FUN_001ccf30(drawable):
       if drawable->field 0x1c < 10.0: update (0x1c = 10.0 (0x41200000));
       if (field 0x20 > 10.0) || (0x1c < 0x20): 0x20 = 10.0;
     for i de 0..0xac: array 0xa8 (elem->0xa8): same via FUN_002b4ee0;
     if self->0x3c: vtable 0x80/8 - self->0x80 (call vs obj!).field 0x3c=0;
     thunk_FUN_00106240 (base-suppl). */
void Page_refresh_002bf790(u64 self) {}

/* 002bfd40 (160B) PAGE-CTOR:
     fields 0x48/0x100 reset; DAT_00404818->0x2d8 SOME-help-obj (fv->vtable +0x84-call
     con self=sel 1, 0); FUN_0014fd40(DAT+0x2e0->0x44, 1) = setup-extra;
     field 0x10c = 1; FUN_002ba150(self, p2, p3) = base; vtable 0x84. */
void Page_ctor_002bfd40(u64 self, u64 p2, u64 p3) {}

/* 002c0250 (1028B) PAGE-INPUT-classify:
     para cada elem en 0x138 (0xa4 elems): FUN_002c96d0(elem->0x14) = clear-list;
     byte 0x28 del elem: mode-select (8 vs 0 else): DAT+0x298->0x1a15 = tag-mask:
       mode 8: cascada de detección (fwd/bwd-tag):
           mode == 2: solo ≠-1 DISPLAY-decentes (0x128 = 2-active-tag);
           mode == 1: (0x128 = 1) si tag and other-tag coincide;
           mode == 0: (0x128 = 0) display-harvest;
       mode 0: unaff_s6_lo = 1; detalle (unaff_s6_lo = 1 default);
       mode else: 1 (o "si 0x1a15-bit-ok; per-bits-clear).
     per-item-loop luego de esto: TOP-set por (bit0 de 0x4c: bVar1 via ==-1
       enum-mode, activation de prefix-toggles fun-002c9630 (selected items).
     "solo confirm-to-0x128: 0x128-list-mask).
     call final: QuadzillaInGameMenus_internal_002ba1b0(self) = fade. */
void Page_inputClassify_002c0250(u64 self) {}

/* 002c0690 (136B) TYPING-ENTRY page ctor (base sub, vtable 0x45ddd0):
     fields 0x48/0x4c/0x16c/0x164/0x168/0x170/0x174/0x17c = 0;
     FUN_0036cb20(self + 0x13c, 0, 0x28) = memset (typing-memory 0x13c..0x163;
     (es un 0x28-buff = name-entry slots)). */
u64 TypePage_ctorSub_002c0690(u64 self) {}

/* 002c07d0 (84B) dtor: free(0x8) if self; if freeFlag: FUN_00103e70. */
long Page_dtor_002c07d0(long self, short freeFlag) {}

/* 002c0830 (192B) CREATE-from-binary:
     FUN_00141810(param_4); FUN_00142330(param_4, 0x437ec8, &fStack, 2) = 2 floats pos;
     QuadzillaInGameMenus_internal_002b9bc0(self, p3, x, y) = base-place;
     vtable 0x90 (text-build), 0x84 (post-create). */
u64 Page_create_002c0830(u64 self, u64 p2, u64 p3, u64 buf) {}

/* 002c0b10 (180B) FILTER:
     si char DAT+0x298->0x7d8 == 0: FUN_0021d9f0 = inventory-base-index;
     sino: FUN_0036e7a0-DAT->0x29c->0x30->0x3c (state-index);
     luego 002bc820(self, p2) + loop 0xa4:
       si limit < (val array 0x164 + stride): field 0xd8-elem = 0 (disabled). */
void Page_filter_002c0b10(u64 self, u64 p2) {}

/* 002c0bd0 (404B) PAGE-REFRESH (dup exacto de 002bf790). */
void Page_refreshB_002c0bd0(u64 self) {}

/* 002c1120 (2864B) NAME-ENTRY RENDER-CORE:
     FUN_002c8f00 (container-alloc-stack); DAT+0x29c->0xc0 (root) = iVar3;
     FUN_002ef480(iVar3) = "tickote-check";
     (si field 0x36d de DAT_00404818->0x298 != 0 || field 0x4 == 2):
       si 0x174 != 0 && mode == 2: DAT+0x29c-entry-explore (names-mode!):
         root-entry loop-combado (0x1cc member->5c != 0 => self == active-game):
           idx = *(byte *)(DAT->0x298->0x544 + ENT*0x3c + 0x204);
           FUN_003230f0(0x544, ENT, 1 << (parent->0x1c4 & 0x1f)) = bit-check;
           serie de OR-por-character-bit (0xb0-fmt-family-loop);
           si uVar5 != 0 y != 8: field 0x1f0-entry = uVar5;
             FUN_002bca10(self, parent->0xf0) = sel-dir (selected);
             field 0x178 = 0x36;
             si < uVar12-bVar1-vs-0x0: field 0x1a10 = (char)uVar5 + '\n'; sino raw;
             bVar2 = true; (mode-done!)
           si !bVar2 && (DAT->0x298->0x36d est-suv): call FUN_002bca60 (state-0F);
         (cada uno con nombre de "TROPHY" y un "char-of-keys");
         multi-instanced per-state (2/1/0 -andra-list (0x438010/18/f8/58/ff8/00/08
           zna single-TROPSADD FLY difierent-name-bits);
        接着 002ba150(call-line) + per-item-check-with-args (0x4c_matrix!)
         per-parent-crowd (404-bit-crowd-check).
       else-mode (si 0x36d!=0 && "d28-0x36d" puede single-TROPSADD fly char-world):
         mode-2/1/0 cascada; (mode 2 es un "free-play-type-and-you-win-it!(
           cell-initialization: idx + 0x36 = 0x544-adm-entry");
         mode-1: "0x6c5-0x6c3-adm-mode check"? NO — mode-1 = "field 0x544 + 0x6c3);
         final: FUN_002c8fb0(master-list, csv-helper 0x2c0660) = render-frame.
     (otro-mode de 0x36e == 0 + entry-0x898->==14: render-frame-mix). 
     luego 002ba150-again; loop 0xa4: item-0x0138-list-item:
       si 0x164-list-idx: FUN_002484c0 (parent-array) - paiement-banko!
       devuelve field 0x164-0x168-set;
     si DAT->0x298->0x7d8: hide-title (vtable 0x14 + vtable 0x3c-0x78);
     final: vtable 0x84; free-stack-list (FUN uStack_18 free)). */
void NameEntry_renderCore_002c1120(int self, u64 p2, u64 p3) {}

/* ===== SECCION C: typing-entry page setup (002c1c70..002c4fb0) ===== */
/* 002c1c70 (100B) TYPE-ENTRY ctor sub (vtable 0x45dd30):
   base-002b94d0; fields: 0x138=0, 0x13c=0, 0x15c=1, 0x160=1;
   0x144/0x148/0x14c/0x150/0x154 = -1 (NO-SELECTION); 0x158 = 0. */
u64 TypeEntry_ctorSub_002c1c70(u64 self) {}

/* 002c1ce0 (96B) dtor: vtable 0x45dd30 + QuadzillaInGameMenus_internal_002b9780. */
long TypeEntry_dtor_002c1ce0(long self, short freeFlag) {}

/* 002c1d40 (308B) CREATE: parse 0x437ec8 (2 floats) + 002b9bc0-base + 002ba680;
   item-loop 0xa4: si item->0xe short == 0: vtable 0x20-get-name y
     FUN_0036ffa8(name, 0x438020, 5) = strcmp (first 5 chars):
       NO-match: self->0x140 = index i (save stamp!);
   call 002c3670 (setup-cursor lists) y vtable 0x84. */
u64 TypeEntry_create_002c1d40(u64 self, u64 p2, u64 p3, u64 buf) {}

/* 002c24c0 (1492B) STATE-DRIVEN (param_2):
     FUN_002c35b0 = clear-all-selected de 0xd8-list;
     param_2 == 1 (LOAD): item-fields de 0xd8 (4/8/10/18/1c) = 1 + set-text:
       0x4381b0 (rider), sprintf 0x4381e0 (name + 0x4084b0-slot-char),
       0x438210, 0x438230, 0x438270 (yes/no); state 0x15c = 0x11 (LOAD-MSG);
       luego 002c3830(self, 2) = highlight-mode-2.
     param_2 == 0xc: call 002c44a0 (state-0x13 setup);
     param_2 == 4 (SAVE): 0x4380d0 + 0x438100 + sprintf 0x438120 (name + 0x4084b0)
       + sprintf 0x438140 (FUN_00338fb0 field 0x540) + 0x438170 + 0x438190;
       0x15c = 0x14 (SAVING-MSG); 002c3830(2).
     param_2 == 0 (MENU): item-field 0xc = 1 + 0x4380b0 (yes/no); 0x15c = 9;
       002c3830(1).
     default: 0x4382a0 + 0x438100 + sprintf 0x438120 + 0x4382c0; 0x15c = 0xa;
     002c3830(2). */
void TypeEntry_stateSetup_002c24c0(u64 self, long state) {}

/* 002c2aa0 (548B) STATE-DRIVEN (segunda variante):
     param_2 ∈ {1, 2, 3}: call 002c44a0 (state-0x13); sino:
     param_2 == 0: 0x4382d0; 0x15c = 0xc; 002c3830(1);
     default: 0x4382f0 + 0x438100 + sprintf 0x438120 + 0x438318; 0x15c = 0xe;
       002c3830(2). */
void TypeEntry_stateSetupB_002c2aa0(u64 self, long state) {}

/* 002c2cd0 (1996B) INPUT-HANDLER (keys switching 0x15c):
     key-down-evt (arg 0x4-0x2): switch(field 0x15c):
       case 5 (ENTER-on-load): if sub-0x160 == 3: leave + parent-0x108-sound;
         elif 0x160 == 0xf: leave + parent-0xf4; else FUN_002c39a0 (load-msg-setup);
         beep 0x110 (b2);
       case 6/7: if 0x160 == 3: leave + parent-0x108; else FUN_002c3d50;
         beep-0x110 (b2);
       case 8/0x10: FUN_002c39a0 + beep-b2;
       case 9/0x12/0x13: field 0x15c = 0; si state->0x160 == 0xb: vtable-0x7c
         (return-parent); else parent-vtable 0x128 (deactivate); beep-b2;
       case 10/0x14: if sub-3: FUN_002c4060(0x158-state); elif sub-0xf:
         FUN_002c4240 (0x158, 1); else FUN_002c3d50; beep-b2;
       case 0xc/0xe: field 0x15c = 0; parent-vtable 0x1a0 (fwd); beep-b2;
         + vtable 0x7c;
       case 0xd: if sub-3: 0x7c > parent-0x108; elif sub-0xf: vtable-0x78 (args 0
            y parent-0xd8->0x88); else FUN_002c39a0; beep-b2;
       case 0x11: if parent->0x30->0x60 == 3: leave + parent-0x108; else:
         FUN_00339330 (0x6c3) + FUN_00339550 (0x6c3 tag) = save-exist-check;
           si no-iStack_4 o ISO==0: FUN_002c3d50; sino FUN_002c4730(media);
         beep-b2;
     key-up-evt (0x28): switch (estado 0x15c):
       0xe: FUN_002c3f10(0x158-id); beep-b2;
       0x11: *(byte *)(DAT->0x298->0x544 + 0x6c5) = 0 (clear!); 0x15c = 0;
         beep-b2 + parent deactivate;
       10/0x14: if sub-3: 004838-leave + parent-0x108-play-sound;
         elif sub-f: leave + parent-0xf4-play-sound; else 002c39a0;
         beep-b2;
       0xd: call 0x4060/0x4240 (per-substate); else 002c3d50; beep-b2;
       5: FUN_002c3bc0 (entry-ovv-start); beep-b2;
       luego FUN_002ba660(self, p2, p3); return 1. */
u32 TypeEntry_input_002c2cd0(u64 self, u64 keyEvt, u64 p3) {}

/* 002c34a0 (268B) PER-FRAME (state-tick): 002ef480 + 002ba150;
     si *(char *)(DAT->0x298->0x544 + 0x6c5) != 0 (save-exists):
       FUN_00339330(0x6c3) -> iStack_4;
       si (parent->0x30->0x60 != 3 || p2 == 0 || (p2 != 0x104 && 0x168 == 0))
         && iStack_4 == 1: call 002c3d50;
       si iStack_4 != 1: call 002c44a0;
     vtable 0x84. */
void TypeEntry_tick_002c34a0(u64 self, int p2, u64 p3) {}

/* 002c35b0 (192B) SELECT-CLEAR: 8 x 0x140-based indices del array 0xd8: = 0. */
void SelClear_002c35b0(int self) {}

/* 002c3670 (448B) CURSOR-EXTRACT: (a) loop de 0xac-elems de 0xa8:
     FUN_0036fa00(copy-name de 0x408398+idx-frame-table); strcmp-like:
       FUN_0036f6b0(str, 0x438370): NO = self->0x144 = idx;
       FUN_0036f6b0(str, 0x438380): self->0x148 = idx;
   (b) loop de 0xa4: item->0xe short == 0: vtable-0x20-get-name:
       FUN_0036f8b8(str, 0x438398): self->0x154;
       0x4383a0: 0x150;       0x4383a8: 0x14c. (cursor-left/right/enter!). */
void SelExtract_002c3670(int self) {}

/* 002c3830 (356B) HIGHLIGHT-SETUP (mode): mode 2: 0x144 = 1; 0x148 = 1;
     0x154 = 0; 0x150 = 1; 0x14c = 1; mode 1: 0x144 = 1; 0x148 = 0; 0x154 = 1;
     0x150 = 0; 0x14c = 0; mode 0: todos = 0.
     (arrays 0xd4/0xd8 de 0x144/0x148 y 0x14c/0x150/0x154!). */
void SelHighlight_002c3830(int self, int mode) {}

/* 002c39a0 (540B) UI-LOAD-MSG (state 0x12): *(char*)(0x544 + 0x6c5) = 0;
     002c3830(1) + 002c35b0; set 0x140-based item-0xd8 + fields:
     0x4383b0 ("LOAD"), 0x438100, sprintf 0x4383d0 (name + 0x4084b0), 0x438400
     ('0'), 0x438230, 0x438270 (yes/no); state 0x15c = 0x12. */
void UiLoadMsg_002c39a0(u64 self) {}

/* 002c3bc0 (392B) UI-OVV-START (state 4):
     0x13c = 2; 0x15c = 4; 002c3830(0) + 002c35b0;
     set-text: 0x438420, sprintf 0x438450 (name), 0x438470, 0x4384b0. */
void UiOvvStart_002c3bc0(u64 self) {}

/* 002c3d50 (448B) STATE-2 SETUP: FUN_0021c110 (GameType-tag 0x6c3);
     0x13c = 2; 0x15c = 2; 0x160 = 2;
     if GameType == 1: 002c3830(0) + 002c35b0; set-text 0x4384d0, sprintf
       0x438450, 0x438470, 0x4384b0;
     else: call FUN_002c24c0(self, 0xc) (donor-state-0x13). */
void UiState2_002c3d50(u64 self) {}

/* 002c3f10 (332B) STATE-0xB-SETUP:
     0x13c = 2; 0x15c = 0xb; 0x160 = 0xb; 0x158 = param_2;
     002c3830(0) + 002c35b0; set-text: 0x438510, 0x438540, sprintf 0x438570 (name). */
void UiStateB_002c3f10(u64 self, u32 param_2) {}

/* 002c4060 (468B) STATE-3-SETUP: FUN_0021c110 GameType; 0x13c = 2;
     0x15c = 3; 0x160 = 3; 0x158 = param_2;
     if GameType == 1: 002c3830(0) + 002c35b0; 0x4385a0 + sprintf (0x438450) +
       0x438470 + 0x4384b0; else 002c24c0(self, 0xc). */
void UiState3_002c4060(u64 self, u32 param_2) {}

/* 002c4240 (596B) STATE-0xF-SETUP: 0x13c = 2; 0x15c = 0xf; 0x160 = 0xf;
     0x158 = param_2; FUN_0021c110 GameType; if == 1 {
       if (param_3 == 0 && FUN_0021c400(0x6c3, 0x6c4, auStack_4de0-catch) == 0)
         si user-index-exist (aiStack_4dc8[0x24 * 0x26d + 0x28 * 0xcf] > 0):
           FUN_002c4730(self, param_2) (please-wait-for-state-0xD);
       else: 002c3830(0) + 002c35b0 + 0x4385a0 + sprintf + 0x438470 + 0x4384b0;
     else: FUN_002c24c0(self, 0xc). */
void UiStateF_002c4240(u64 self, u64 p2, long p3) {}

/* 002c44a0 (644B) STATE-0x13-SETUP: *(char *)(0x544 + 0x6c5) = 0 (reset!);
     002c3830(1) + 002c35b0; set-text: 0x4385e0 (yes-no?)
     + sprintf 0x438610 (string 0x544 + 9) + sprintf 0x438630 (name)
     + 0x438658, 0x438400, 0x438230, 0x438270; state 0x15c = 0x13. */
void UiState13_002c44a0(u64 self) {}

/* 002c4730 (128B) "PLEASE-WAIT" STATE-0xD: 0x15c = 0xd; 0x158 = param_2;
     002c3830(2) + 002c35b0; item-text 0x438670 (only 1 msg!).
     else-reset-item-0x0x140-secondary = 1. */
void UiPleaseWait_002c4730(u64 self, u32 param_2) {}

/* 002c47b0 (100B) LEAVE-ATTRIG-BAG (vtable-0x1c-call): field 0x4c = 0x48;
     vtable 0x1c-call; si state 0x160 == 0xb: parent 0x54->0x5c = 0;
     field 0x160 = 1. */
void UiLeave_002c47b0(int self) {}

/* 002c4820 (132B) OVERFLOW-ENTRY-ctor-sub (vtable 0x45dc90):
     base 002b94d0; FUN_00151d60(self + 0x140) = ContainerList-init;
     fields 0x38/0x158/0x138/0x15c = 0; 0x13c = 1; 0x154 = 0;
     ContainerList_internal_00151d90(self + 0x140, 1, 0x10) = init-elist-cap-0x10. */
int OvfEntry_ctorSub_002c4820(int self) {}

/* 002c48b0 (116B) dtor: vtable 0x45dc90; free de 0x148-list (if self != -0x140);
     base QuadzillaInGameMenus_internal_002b9780; free. */
long OvfEntry_dtor_002c48b0(long self, short freeFlag) {}

/* 002c4930 (312B) CREATE-OVF (arg 5):
     parse-floats (0x437ec8); field 0x13c = param_5 (mode);
     002b9bc0-base; 002ba680-item-toggles; 
     item-loop 0xa4: array 0xa0-elem->0x4 == &LAB_002debd0-mach: item->0x8 = self + 0x138;
       elem->0x38 short == 0x15 (special-active): FUN_00151e10(self+0x140, idx);
     vtable 0x84. */
u64 OvfEntry_create_002c4930(u64 self, u64 p2, u64 p3, u64 buf, u32 mode) {}

/* 002c4a70 (404B) refresh (dup exacto de 002bf790 family). */
void OvfEntry_refresh_002c4a70(u64 self) {}

/* 002c4c10 (784B) SECOND-ENTRY INPUT-HANDLER (vtable-simplified):
     if field 0x104 == 0:
       si field 0x138 == 0 && (m+8 == 0):
         keys como 2/3/4/0x28 (0x138 = tag-of-lists; c = field-0x13c);
         keys 2/3 = LEFT-RIGHT-SELECT (cap 0xb4-1-cyc; beep-1 (b1)); 
         key 4 = "prev-toplevel-item (self + 0xb0 + 0x48*4 elem): vtable 0x10-call
           (args 4, keyEvt)";
         key 0x28 = switch (0x13c):
           0: parent-0x168 = 0; si 0x38 == 0: hace pause-continue
             (iRam00489038->0x50 vtable 0x24/0x28) + parent-vtable 0x1a0 (fwd);
             else: back-into mainmenu (vtable-0x78 call, args self, keyEvt-8);
           else (0x13c != 0): call 0x7c + parent 0x54-0x5c <- 0 (clear-flag);
       (else la fun llama input-3'no-continue desde - virtuales = base-002ba660!);
       FUN_002ba660 (base-input); return 1. */
u32 OvfEntry_input_002c4c10(u64 self, u64 keyEvt, u64 p3) {}

/* 002c4f20 (140B) PER-FRAME-ovf-hook: FUN_002ef480 + FUN_001f9e90 (DAT-0x40);
     002ba150; clear fields 0x158/0x138/0x15c = 0; vtable 0x84. */
void OvfEntry_tick_002c4f20(u64 self, u64 p2, u64 p3) {}

/* 002c4fb0 (76B) LEAVE (small): field 0x4c = 0x48; FUN_001f9f60(DAT-0x40);
     vtable 0x1c-call. */
void OvfEntry_leave_002c4fb0(u64 self) {}

/* 002c5000 (2008B) RESULTS-OVF RENDER (3 entries!):
     if field 0x13c == 0:
       loop de 3-entries del param_2-buf (stride 8 = idx-char + float-time):
         get-item-idx (FUN_00151fe0); cVar2 = char; item-vtable:
         si cVar2 == -1: vtable 0x1c-call (0x4386e0 = emtpy-string);
         sino: FUN_00320d90(cVar2, &iStack_10, &iStack_c) = get-id + bank-desc;
           fVar8 = *(float *)(param_2 + 4-Offsets):
             format-decimals (0.0: "  "; 5999.99<: MAX; -5999.99>: MIN; other:
               mm:ss.dd);
           sprintf 0x4386d0: (DAT->0x298 + iStack_c * 0x7c + fields 0xe84 [bank-pos]
             + iStack_10 * 0xd0 + 0x4c, (bank + 0xe30), &time);
           vtable 0x1c-call (set-text 0x104); 
         field->0x30 bit0-set (enable!); item->0x48 (idx = 0x12) = index
         (matches-case-собер) = 0x030-0x154-arrow-always; return base.
     else (0x13c == 1 = REVERSE): cVar2 = FUN_00320d80 (DAT+0x188c, 0x298->0x8):
       player-type-check sobre cada item:
         si item char == cVar2: item-enable (bit0-1);
         else: vtable 0x3c-call (0x78) + disable-bit;
       dejamos fuera-of-check-para-0x154-ONLY cuando -matching-char:
       loop-indistinct-no-ESSE; y al final: item->0x48 (idx = 0x12) = 0. 
     002ba1b0 (redraw) + vtable 0x84. */
void OvfEntry_render_002c5000(u64 self, int param_2) {}

/* ===== SECCION D: small-symbols widget clasificada (002c57e0..002c5c10) ===== */
/* 002c57e0 (64B) DUD-UP (002b47f0 base + clear bit0 de 0x4c). */
u64 IconDudUp_002c57e0(u64 self) {}

/* 002c5820 (84B) dtor: base 002b48b0 + free. */
long IconDudUp_dtor_002c5820(long self, short freeFlag) {}

/* 002c5880 (244B) ICON ctor (vtable 0x45dc70):
     base-002df2d0(self, 0); vtable 0x45dc70; field 0x34 = param_2;
     field 0x38 = 0xffff (special); bits 0x30 = clear bit2-6 (0x37)&0xC7: set-bit 8;
     field 0x31 = 0xff (alpha-max); fields 0x40/0x44/0x3c = 0. */
u64 IconDud_ctor_002c5880(u64 self, u32 param_2) {}

/* 002c5980 (96B) dtor: vtable 0x45dc70 + 002df350-base. */
long IconDud_dtor_002c5980(long self, short freeFlag) {}

/* 002c5a40 (164B) FOCUS-SWITCH (typed-0x4/0x6):
     key ∈ {4, 6}: FUN_001c2bd0(sound, 2, 0, 0) (beep-alternate-2); 
     else: FUN_001c2bd0(sound, 3, 0, 0) (beep-alt-3);
     field 0x40-ptr: vtable 0x2c+8 (call label-with-0-arg), field 0x40-based-on-0. */
u64 IconDud_focusSwitch_002c5a40(int self, int p2) { return self; }

/* 002c5af0 (288B) ICON-POSITION-PARENT (parent-0x14 y 0x11-lists):
     (only si bit6 de 0x30-active) vtable 0x34 (set-size args 0xbf-> + 0xc-get =
       field-0-0x14-parent), vtable 0x3c (0xf4-short!);
     family-fun-> (0xc8-style set-bits & field 0x14): FUN_003435b0-checks 
       (0xc8 + 0x3c fields con item-0x14 + 0xc8-loc): FUN_003435b0-result;
     si field 0x40-list: parent 0x14-item table (list-0x11-style): variante 
       vtable-0-34-0x3c-call-recursiva. */
void IconDud_parent_002c5af0(int *self) {}

/* 002c5c10 (564B) ICON-POSITION-MATRIX (parent-XY + per-table collect):
     vtable 0x28 (get-parent-xy) => fStack-10/fStack-c;
     tabla 1 (parent->0xc0 + idx*4 -> p2 + parent->0xe4 idx*8-xy-offset):
       *p-c-0x42 = fStack-10 + (float)xy-word;
       *(p [1] = fStack-c + (float)xy-word (per-pcs-1: detached-grid);
     tabla 2 (parent->0xcc/0xd0/0xe8): same-style (0xc/0x14-list-counts);
       (por bits de 0x30-active: vtable 0x34 + 0x3c-call per-parent-args #########
     (0xec/0xf4 + idx): per-item-relative. */
void IconDud_matrix_002c5c10(int *self) {}

/* ===== SECCION E: name-typing widget (002c8bd0..002c9270) ===== */
/* 002c8bd0 (148B) NAME-TYPING SETTER:
     param_2 == 0 (reset): field 0x48 = 0x41 ('A'); fields 0x49..0x4f = 0x20
       (8 espacios);
     param_2 != 0: FUN_00370160(self+0x48, param_2, 8) = strcpy-8max;
       FUN_0036fb98(str) = strlen: field 0x54 (idx [0x15]) = len - 1;
     pos-add (field 0x50-0x53 = 0) reset; vtable 0x1c (label set), 0x18 (item-done). */
void NameTyping_setter_002c8bd0(u64 self, long param_2) {}

/* 002c8c70 (224B) POS-UPDATE-BASE (just table-1 de parent 0xc0):
     vtable 0x30 (base-xy get) => fStack; FUN 0x70-lookup arg 0x15 = idx;
     set: *p = fStack-10 + idx-of x (parent-0xc0-list) xy-word = 1-off. */
void NameTyping_position_002c8c70(int *self) {}

/* 002c8d50 (56B) SMALL-TYPING-WIDGET ctor: base-002c5880 + vtable 0x45d9b0;
     field 0x48 = 0; return self. */
u64 SmallTyping_ctor_002c8d50(u64 self) {}

/* 002c8d90 (96B) dtor: vtable 0x45d9b0; base-dtor 002c5980; free. */
long SmallTyping_dtor_002c8d90(u64 self, short param_2) {}

/* 002c8df0 (260B) FOCUS-ENTER (key 4):
     FUN_00339330(0x540, 0x6c3-tag) -> iStack_4 (save-exist);
     parent 0xc0->0xf4: vtable 0x78-call (args self->0x34, self->0x34->0x88);
     si iStack_4 == 1: FUN_002c4240(parent-0xf4, self->0x48, 0) = LOAD;
     sino: FUN_002c44a0(parent-0xf4) = SAVING (state-0x13);
     item-vtable 0x7c (continue); luego 002c5a40(self, 4, p3) (sound-2); return 1. */
u32 SmallTyping_onKey_002c8df0(u64 self, long p2, u64 p3) {}

/* ===== SECCION F: AudioBank-classes (002c9e30..002cae30) ===== */
/* 002c9e30 (436B) AUDIO-BANK-ctor (12 sub-stride 0x14-lists):
     FUN_002184b0 x 12 + FUN_002184e0 x 12 (alloc 0x10). */
int AudioBank_ctor_002c9e30(int self) {}

/* 002ca1f0 (396B) AUDIO-MUSIC-ctor: base 002c9e30 + defaults:
     0xb4 = 15.0, 0xb8 = 30.0, 0xbc = 0.5, 0xc0 = 70.0, 0xc4 = 100.0,
     0xc8 = 1.0, 0xcc = 0.15. */
int AudioMusic_ctor_002ca1f0(int self) {}

/* 002ca380 (324B) audio-bank dtor: 12x base-list clear + free-groups. */
long AudioBank_dtor_002ca380(long self, short freeFlag) {}

/* 002ca4d0 (84B) AUDIO-SMALL ctor (2 lists 0x14 + 0x28). */
int AudioSmall_ctor_002ca4d0(int self) {}

/* 002ca530 (128B) audio-small dtor. */
long AudioSmall_dtor_002ca530(long self, short freeFlag) {}

/* 002ca5b0 (540B) MAIN-AUDIO-INSTANCE ctor (vtable 0x45e3f0):
     base-001c4580; 9 list-init con 001519e0 (0x240..0x2e0) + 00151a10 (alloc-0x10);
     fields: 0x20c/0x210/0x220/0x224/0x22c/0x200/0x204/0x208 = 0;
       0x214 = 0.25f; 0x228 = 1; 0x218 = 1.0f; 0x234 = 15.0; 0x238 = 30.0; 0x23c = 0.15f;
     0x2f4..0x304 = -1 x 5 (last-played-tracks); 0x230 = 0. */
int MainAudio_ctor_002ca5b0(int self) {}

/* 002ca7d0 (284B) main-audio dtor: FUN_002cac00 (release sounds de 9 listas) +
     free de 9 arrays + FUN_001c45e0-base + free. */
long MainAudio_dtor_002ca7d0(long self, short freeFlag) {}

/* 002ca8f0 (260B) SETUP:
     fields 0x200 = param_2; 0x204 = amiga->0x178 + 0x44; 0x208 = amiga->0x908;
     si DAT->0x298->0x4 == 9: {500.0, 3000.0} (uStack-20/1c); else: param_3 fields;
     fields 0x234/0x238 = param_3 0xb4/0xb8 x 1.46666 (FPS-scale);
     0x218 = param_3->0xbc; 0x23c = param_3->0xcc;
     si param_4 & 8: 0x220 = 1; 
     FUN_002cae30 (start-sounds) + FUN_001c4660 (music-start, 0x42c80000,
       offsets 0x4a9120, arge-2, 0, 0). */
void MainAudio_setup_002ca8f0(u64 self, u32 amiga, u64 p3, ulong p4) {}

/* 002caa00 (192B) SOUND-TOGGLE (param_2 = bool):
     FUN_001c15b0 = getter; si no-valid: return 0;
     si param_2 != 0: si 0x230 != 0: return 0; sino: vtable-0x50 (start), 0x230 = 1,
       return 1;
     si param_2 == 0: si 0x230 == 1: vtable-0x50 (0), 0x230 = 0, return 1. */
u32 MainAudio_soundToggle_002caa00(int self, long param_2) {}

/* 002caac0 (108B) PER-FRAME-AUDIO: si 0x230 == 0: field 0x224 = 0;
     FUN_002cb1f0; si 0x224 == 0: FUN_002cb790 (tick-sound); FUN_002cab30;
     FUN_001064b0 = super-tick. */
void MainAudio_tick_002caac0(u32 self, u64 param_2) {}

/* 002cab30 (52B) SOUND-POSITION: vtable 0x80-call args (0x200 + 0x720,
     *(int *)(0x200 + 0x150) + 0x270); return 1. */
u32 MainAudio_soundPos_002cab30(int self) {}

/* 002cab70 (104B) SND-MODE-SWITCH (bits 0x1c0-0x2):
     si bit 0x1c0-0x2 active: field 0x20c = 9 + pop-de-lista-0x2e0 +
       FUN_002cb8e0 (set-music-seq); field 0x210 = 1;
     else: FUN_002cb610 (over-listen-mode). */
void MainAudio_modeSwitch_002cab70(u64 self) {}

/* 002cabe0 (32B) helper exacto (return 1!): solo de genucci re-Map. */
u32 MainAudio_modeSwitchHlp_002cabe0(void) {}

/* 002cae30 (948B) SETUP-SOUNDS-9-LISTS:
     per-list de param_2 (0x28/5/10/f/14/23/19/1e/0 fields):
       FUN_002185e0 (get-id) + FUN_0014de60 (play-sound, args (0x1c4->0xc0-mod,
         self->0x30, id, ...1, 0, 0)): almacenar handle en 0x2e0/0x254/0x268/
         0x27c/0x290/0x2cc/0x2a4/0x2b8;
     main-list (en otro pool 0x81!): igual de la lista #0 (param_2, idx, id-f 0x81).
     final: FUN_001c15c0(self, lVar2, 0) = enable-parent. */
void MainAudio_setupSounds_002cae30(u64 self, u64 p2) {}

/* ===== SECCION G: static-buffer helpers (0x4a9550 64-byte text scratch) =====
   los helpers escriben text-formatted strings al buffer estático 0x4a9550:
   - 002dd410 (156B): sprintf 0x43a678 (fixed msg); return 0x4a9550.
   - 002dd4b0 (264B): get-player-stat by param_1 (índice):
       0x918==0: si fVal(0x884->0x5b4)==0: 0x43a598; si &0x20-feira-bits-off
           0x43a5a0/iVar2*0x5b8; else 0x43a5a0 solo;
       else: 0x43a5a0 con (int)*(float *)(iVar1 + 0x920).
   - 002dd5c0 (696B): time-formatter (0x4a9550 format de param_1):
       0.0->0x43a5b0, >5999.99->0x43a5c0, <-5999.99->0x43a5d0, neg->'-'-move-up;
       si no: "mm:ss.dd" (via 60000/6000/100-formats).
   - 002dd880 (68B): sprintf 0x43a5a0, arg DAT->0x298->0x578.
   - 002dd8d0 (72B): sprintf 0x43a680 con 0-remover (field 0x34 == 1 → 0).
   - 002dd920 (160B): sprintf 0x43a598 (param_1 == 0) / 0x43a688 (->0x14 == 0) /
     0x43a690/98 (status de 0x14-list-0x4c-bit0-checked: "bright-dark").
   - 002dda50 (156B): sprintf parent->0xcc - item->0x30->0x170 + 1; neg->0x43a598.
   - 002ddaf0 (84B): sprintf iRam->0x220 + 1.0.
   - 002ddbc0 (140B): sprintf field 0x814 + 1; neg->0x43a598.
   - 002ddc50 (332B): (0x1cc):
       si 0x1cc == 0 -> 0x43a598; si-field-0xa4 == 2:
         si 0x298->0x10 < 2: sprintf 0x43a6e8 (0x298 + 0x67b); sino: "Sorry" 43a6e0;
       elif ==1: "Congratulations" (0x43a6d0);
       elif ==0: loop de 4-scores: si 0x4c-list: sprintf 0x43a6b0 (idx x 9 + 0x67b).
   - 002ddee0 (388B): mensajes DERP (YESSS GET-REKT-*-state-of-trophy):
       si 0x1cc == 0 || 0x5c == 0 || 0x36d == 0: 0x43a598;
       elif 0x1f0 == 1: "You have won a gold trophy!" (0x43a7d0); == 2: silver
         (0x43a7b0); == 4: bronze (0x43a790); else: sprintf 0x43a7f0/0x43a820
         con (0x544->+0x1e0-char).
   - 002de070 (108B): sprintf field 0x1cc->0xa8.
   - 002de0e0 (188B): sprintf by param_1-idx-check + 0x1c0-array (o FUN_00322d40)
     + 0x36e; formato 0x43a5a0.
   - 002de1a0 (116B): sprintf por (0x1c0-count de list) (param_1-idx).
   - 002de220 (224B): FUN_00322ed0 (cross-check de 0x36e + 0x1890); sprintf
       0x43a5a0; else 0x43a5a8.
   - 002de300 (252B): Championship-Over check: (0x36e == 0):
       "Championship Over!" (0x43a870); cVar3==0: sprintf 0x43a850-arg (0x298+0x67b);
       cVar3 == 8: "Championship Over!"; else-arg-msg.
   - 002de400 (404B): "Championship Over!" para 0x43a900 / 0x43a8d0 / 0x43a890:
       (state-fast + 0x43a790/0x43a7b0/0x43a7d0 Trophy-check);
       cVar3 == 1/2/4: trophy-strings (multi-copy de 43a7yx-string);
       (fields: 0x30-0x138-0x7c diag.Defaults-fmt). 
   - 002de5a0 (236B): "Points to advance to the next cou..." (0x43a980) por cVar2
     check; elif 0x43a930-arg; else "Championship over!" (0x43a960).
   - 002de9a0 (300B): sprintf "Continue" (0x43ab68) si 0x36d==0 || 0x4 == 2;
     de: cVar3-0x43aa48 = "Restart Race" (0x43aa48) o "Continue Championship"
     (0x43ab50); en 0x43ab50-check: disable-video (bits 0x30 + 0x31-0x78-fade).
   - 002dead0 (96B): sprintf (field 0x88 + 1) - "NEXT-NUMBER" (0x43ab78).
   - 002deb30 (148B): sprintf (idx*9 + 0x67b de 0x298) - si < 5-y-ok en 0-x-1;
       else-0x43a598.
   - 002ded30 (236B): sprintf "Change ATV and Rider" (0x43ac10); de-check igual.
   - 002dee20 (236B): sprintf "Quit to Championship Menu" (0x43ac30).
   - 002def10 (200B): sprintf "Quit to Main Menu" (0x43ac50); elif de-check
     hizo: sprintf "Trophy Presentation" (0x43ac70); field 0x48 = 1.
   - 002defe0 (92B): sprintf (int)*param_1 (0x43a5a0).
   - 002df040 (100B): sprintf (int)*(float *)param_1 (cast).
   - 002df270 (96B): sprintf por FUN-0x43a598 (field 0x544 + 9) - name.
   - 002df2d0 (128B) STREAM-ITEM-ctor base (vtable 0x45f2f8):
       FUN_001a98a0 x 2 (0x14/0x1c-sub-init); fields 0/1/2 = 0; 0x4 = param_2;
       0x5-0x8 = 0; 0x3 = -1; 0x9 = 0xff; 0xa = 0.
   - 002df350 (124B) STREAM-ITEM dtor: field-0 si no-null: vtable-0x8-y-call;
       (special vtable-call no-args + free-tag) + fun-free 0x < param_2.
   - 002df3d0 (84B) CALL-FUNC-helper: param_2 == 0: get-from-fields 0x2/0x1
       else-0x1+y; (*pcVar1)(param_2); vtable 0x1c-set-item.
   - 002df430 (3208B) BOUND-SETUP (MY-FULL-TEXT switch(param_2) - 0x42-cases):
       set-func-ptr + register-item-into-fields + display-name-select;
       24-case-table-pieces: las funciones de label genérica-LIB_002db1d0/-LEFT/
       -UP (función según el caso) - es el "harness" de binding funcs UI;
       (los cases usan FUN_002db860/b950/bbe0/bea0/c260/cd20/b270/b2f0/b360/b3d0/
        b520/b7d0/c220/... (libers del archivo-0x2db-0x2df)).
void NameEntry_harness_002df430(u64 self, u64 param_2) {}
*/

/* ===== SECCION H: audio-field-names + helper-splits (002c9cb0..) ===== */
/* 002c9cc0 (248B) SOUND-CREATE-HELPER:
     FUN_00103e30(0x1d0, 0x439070, tag 0x48) = alloc-handle;
     FUN_0014dfd0(handle, DAT->0xc0, param_4, 1) = init;
     *param_1 = handle; parent-vtable 0x18-call (args: param_2, param_3, 3, 0, 0);
       si no-match: free-fam + return 0; sino: vtable 0x38-call (volume = 100);
     return 1. */
u32 SoundCreate_helper_002c9cc0(int *result, u64 p2, u64 p3, u64 p4) {}

/* 002c9dc0 (104B) AUDIO-LIST-CLEAR: loop de pop-list (FUN_002ac550) +
     release-handle (FUN_00103df0 tag 0x5d). */
void SoundList_clear_002c9dc0(u64 list) {}

/* 002c9ff0 (504B) SOUND-INSTANCE-DTOR-FULL: 12x clear-list (0x1c..0xf0) de
     main-audio + free-de-12-buffers + main-free + free. */
long SoundInstance_dtorFull_002c9ff0(long self, short freeFlag) {}

/* ===== SECCION I: QuadzillaInGameMenus-addresses-helpers (0x2bf690..0x2c0 etc) ===== */
/* 002bf690 (244B) PAGE-BASE-CREATE-FROM-BIN:
     FUN_00141810(param_4) + FUN_00142330(param_4, 0x437ec8, 2-floats);
     FUN_001421b0(param_4, 0x437c28, 0, &tag) = opcional-index;
       si tag != 0: FUN_00103d80(tag, 4, 0x4378f0, 0x80a) = C-array -> field 0x138;
     002b9bc0-base + vtable 0x90 (text-setup) + 0x84 (create-done). */
u64 PageBase_createFromBin_002bf690(u64 self, u64 p2, u64 p3, u64 buf) {}

/* 002c0720 (168B) PAGE-DTOR-FULL (vtable 0x45ddd0):
     si 0x164: FUN_00103df0 (free-list, tag 0x95c);
     si 0x168: FUN_00103df0 (tag 0x95d);
     si 0x170: FUN_0034cfc0 (dynamic-dtor-fun 0x2c07d0);
     base 002b9780 + free. */
long PageBase_dtorFull_002c0720(long self, short freeFlag) {}

/* 002c08f0 (536B) PAGE-POST-PARSE-SETUP:
     base-002ba680; FUN_0021d9f0(DAT->0x298);
     alloc: field 0x164 (tag 0x98a), field 0x168 (tag 0x98b);
     read 0x437fc0 -> field 0x174 (list-count!);
     per-item-loop: sprintf-name (0x437fd0, i+1); FUN_001421b0 (list-tag):
       si tag > idx-limit (FUN_0021d9f0): field 0xd8 = 0 (disable!);
       field (+0x164-list) = tag-count.
     si field 0x174: alloc-container (0x174 * 0x14 + 0x10, tag 0x99a) +
       FUN_0034d200 (data-set [0x2c9070, 0x2c07d0, 0x14, 0x174-stride]) = field 0x170;
       per-item: ContainerList_internal_002c90a0 (stride-0x14-init).
     luego loop de 0xa4: si item->0x38 short == 0x16:
       FUN_002c9120(field-0x170 + (item->0x48 - 1) * 0x14) = set-bucket! */
void PagePost_setup_002c08f0(int self, u64 param_2) {}

/* 002c59e0 (96B) STREAM-FACTORY: FUN_00103e30 (0x4c, 0x4378f0, 0xf68) alloc;
     si ok: FUN_002b4f30 (init) => *param_1 = handle (else-null). */
u64 StreamFactory_002c59e0(u64 resultPtr) {}

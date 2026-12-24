/* Batch9: QuadzillaWidgetText + QuadzillaDisplayOverlay (Overlays) */

/* ==== QuadzillaWidgetText == 18 funcs (vtable-0x45d790/0x45d6d0) ==== */
/* 002ad410 (68B) SHOW-SWAP: base-00235050 + field-0x130 = 1 + si-0x114:
     FUN-002ad560 (arg-0x118-show-id!); */
void WidgetText_show_002ad410(u64 self) { /* show */ }
/* 002ad460 (72B) HIDE-SWAP: base-002350d0 + si-0x114 == 0: field 0x130 = 0; sino:
     FUN-002ad560 (arg-0xfc-hide-id!); */
void WidgetText_hide_002ad460(u64 self) { /* hide */ }
/* 002ad4b0 (48B) HIDE-BASE: FUN-00235160-base + 002ad560-0xfc-args; */
void WidgetText_hideBase_002ad4b0(u64 self) { /* hide-base */ }
/* 002ad4e0 (116B) TICK-FREE (per-0xf4-count-of-0x68-0xc-arg-args: element-vtable-
     0x14-y-call); */
/* 002ad560 (124B) ALPHA-SET (arg-param_2-de-elem-args-fieldito-vtable-0x34); */
/* 002ad5e0 (96B) CHILD-SELECTOR-ctor (vtable-0x45d790): base-00234ed0 + zero-fields
     0x68-0x74 + field-0x70-0x74 = 0xffffffff + field-0xc8-byte = 1-init; */
u64 ChildSel_ctor_002ad5e0(u64 self) { /* ctor */ }
/* 002ad640 (128B) dtor (de-0x68/0x6c-list-release + base-00234f50); */
long ChildSel_dtor_002ad640(long self, short freeFlag) { /* dtor */ }
/* 002ae220 (88B) PER-FRAME (de-arg-0x7c-0xc8-check: (si-missing-Y-y-0xc8:
     FUN-002b4bd0 (arg-0x6c-el) else-0x68-el (el-«-args-of-args-«;
   (base-FUN-00106370-refresh!); */
void ChildSel_tick_002ae220(u64 self) { /* tick */ }
/* 002ae370 (52B) TICK-RESET (fieldit-0x7c-0xc4-0-refresh); 002ae540/0x2ae550 (12-8B
     (byte-0xc8-fieldot-args-1/0-)); */
/* 002ae560 (52B)/002ae5a0 (96B) ctor/dtor-vtable-0x45d6d0-de-cascade; */
/* 002ae600 (40B)/002ae630 (40B) mini-ctor-FUN (de-00239420-y-«-args!); */
/* 002ae750 (224B) FLAGS-PACK (de-(fieldot-0x70-args-de-click-parent-arg-#»: */
void WidgetFlags_pack_002ae750(int self) { /* flags-pack */ }

/* ==== QuadzillaUIWidgets_internal_002ad1f0 (540B) STRING-TABLE-LOADER ===== */
/* 002ad1f0 (540B) PARSE-STRING-LIST (per-arg-2-stream-of-fun-arg-base;
   (de-arg-de-«-args-FUN-00371398 walk-of-args-«; per-field-0x-«-в-ф-акы-arg-«...;
       de-«-«-la- args-f f-cg-set-de-args-«-« ( 0x-«-"-"-« (+-б;
   (per-field-0x-b-arg-args (arg-« (functo-2-args-args!; */
void UIWidgets_parseStringList_002ad1f0(int self, u64 param_2) { /* parse */ }

/* ==== QuadzillaUIWidgets_internal_002ad6c0 (2904B) WIDGET-CREATE-DUAL ===== */
/* 002ad6c0 (2904B) DUAL-CREATE (per-args-de-arg-fam-packageof-arg_elementos-«;
  per-segment-arg-length-checks: (de-args-«-0x0x-в «-í- « «-б_0x-« -0x-«-« ")

    de-« (0x-« "-к-лc].
u64 DualCreate_002ad6c0(u64 self, u64 p2, u64 buf) { /* dual-create */ }

/* ==== QuadzillaDisplayOverlay == 11 funcs (vtable-0x45f280) ==== */
/* 002e00c0 (196B) PICK-XY (de-arg-0x0x-args-field-0-0x4c-args-de-args-launch); */
/* 002e0190 (84B)/002e01f0 (96B) / mini-lst-zero + dtor-release;
   002e0250 (140B) PICK-XY-SET (de-pkgs-« ( de-аргументы-).∭
   002e02e0 (40B) list-zero-8;
   002e0480 (120B)/002e0500 (124B) ctor/dtor (vtable-0x45f280-base-00105b30: fields-
     0x30-0x44 = 0 / -1-args-`-«;
   002e06c0 (164B) CREATE-ENTRY (de-FUN-001421b0-arg-fields + sprintf + 002e0770);
u64 DOverlay_ctor_002e0480(u64 self, u32 p2, u64 p3) { /* ctor */ }
u64 DOverlay_ctor2_002e06c0(u64 self, u64 p2, u64 p3, u32 p4) { /* ctor-2 */ }

/* ==== QuadzillaOverlays_internal_002e0310 (368B) FAMILY-RELEASE ===== */
/* 002e0310 (368B) per-pkgs-of-args-release fields cascading-calls (0x-«-hí-!) */
long OV_famRelease_002e0310(long self, short freeFlag) { /* release */ }
/* 002e0580 (312B) FAMILY-CREATE (de-args-„- la-... (fun-args-cfg (el-­-­—стр; */
u64 OV_famCreate_002e0580(u64 self, u32 p2, u32 p3, u32 p4) { /* fam-create */ }
/* 002e0770 (3264B) FAMILY-PARSE (de-args-per-pkgs-pkg-per-pkgs-vtable-... („-«.)

    (de--por-som-struct pack-args). */
void OV_famParse_002e0770(u64 self, u64 p2, u64 p3) { /* fam-parse */ }

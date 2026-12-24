/* Batch8: CameraController + RaceStatus + Mesh-internal */

/* ==== CameraController == 15 funcs ===== */
/* 001ace60 (124B) ChildCam-dtor (vtable-0x454500): free-de-field-0x38-args-tag-0x1a */
long ChildCam_dtor_001ace60(long self, short freeFlag) { /* dtor */ }
/* 001ad080 (132B) CHILD-ADD (list-grow tag-0x50): realloc-realloc-con-args-de-child-add */
u32 ChildCam_add_001ad080(int self, u32 p2) { /* child-add */ }
/* 001ac9d0 (304B) CHILD-STORE-ENTRY (0x50-stride-args-pkgs-de-args): de-args-pkgs
   fields (0x34-0x44-pkgs-de-machine-pack (arg-« dest-«-0x- args; */
u32 ChildStore_entry_001ac9d0(u32 p1-p5, int p6, u64 *p7-p10) { /* entry-pkgs */ }
/* 001acb00 (140B) CONTROLLER-ctor (vtable-0x454460):
     fields-0x34-0x38 = 0; field-0x44-byte = 0; field-0x3c = 1;
     field-0x40 = 0x7f7f7f; field-0x30 = 0; byte-0x45-bit0-set + bit1-clear; */
u64 CamCtrl_ctor_001acb00(CameraController *self) { /* ctor */ }
/* 001acb90 (156B) dtor: free-0x38-arr + release-field-0x30 + base; */
long CamCtrl_dtor_001acb90(CameraController *self, short freeFlag) { /* dtor */ }
/* 001acde0 (40B) SET-ARGS: field-0x3c = 2 + field-0x40 = param_2 + byte-bit0-set; */
void CamCtrl_setArgs_001acde0(int self, u32 p2) { /* set-args */ }
/* 001ace10 (68B) mini-ctor (vtable-0x454500-fields-0x30-0x3c = 0-4); */
u64 CamCtrl_mini_ctor_001ace10(u64 self) { /* ctor-mini */ }
/* 001acee0 (108B) FAIL-CHECK: FUN-00106230-0-check: (si-param_2 == 0:
     element-vtable-0x10-call-release + self = 0; sino: (arg-arg-field-0x3c = param_2) */
u64 CamCtrl_failCheck_001acee0(u64 self, long param_2) { /* fail-check */ }
/* 001acf50 (292B) CAMERA-TICK (de-args-vu0-pipeline-de-« (1-marco-pkgs-de-«:
     (de-arg-0x3c: FUN-0011ae30 (arg-pack-cam));
     (si-piVar1-selected-of-arg-0x38-0x34-idx-de-c- «-пkgs `. (per-vtable-0x14-show;
       (si-check-shot: (FUN-0011ad90 (cam-pack-args-de-«. else-args: same-cals-y-vtable-0x80;
         elem-vtable-0x38-args-pkgs-«- (“.
     FUN-001064b0 (base-«. */
void CamCtrl_camTick_001acf50(u32 param_1, u64 self) { /* cam-tick */ }
/* 001ad110 (376B) SWITCH-CAM-BY-DX (de-arg-fam-pizo-checks:
   per-0x30-count-of-0x38-array: si-match: break-iVar5;
   (zero-vec 0x60-args-«-( фун el l-«-е- «;.if-field-0x36-args-count-check (<-1-...
   (arg-fun-0x1a-args (per-args-args-‘-«-arg-т-«-«-«}]
   fun-fields-«-arg-args-« (fun上市的-«- -4-args-transition! */
u32 CamCtrl_switchCam_001ad110(int self, int p2, u64 p3, long p4..p6) { /* switch-cam */ }
/* 001ad290 (64B) MESH-ctor-sub (vtable-0x454580/0x454588 via-001b10d0-base!); */
u64 CMesh_ctor_001ad290(u64 self) { /* ctor-sub */ }
/* 001ad2d0 (108B) MESH-dtor (vtable-0x454580 + 001b1140-base + free); */
long CMesh_dtor_001ad2d0(long self, short freeFlag) { /* dtor */ }
/* 001ad340 (152B) CREATE-NAME (via-FUN-001b1430-args-de-arg-pkgs-vtable-0x8c-de-
     (walk-arg-«- -0x-«-«- «-..; */
int CMesh_create_001ad340(int self, u64 param_2) { /* create */ }
/* 001ad460 (2484B) STRINGS-TABLE-PRODUCER (register-0x-…-стр-pkg-dns-pkgs-arg:
     vtable-0x24-args-by-tag: strings-table (0x4227_PARAMETER-mux-pkgs-dos-
     -el-tv (el-arg-...": 0x3bf540/0x3b5680/... (66-calls-de-«- («: !")))
     (65x-...-« the-family-« (« -e ( fun '_-- «. */
int StrTbl_producer_001ad460(StringTable *self) { /* strings-producer */ }

/* ==== Mesh_internal_001acc30 (424B) MESH-VERTEX-LIST (element-based-de-args: */
u64 MeshVertList_001acc30(u64 self, u64 p2, u8 p3, int p4, int p5, long p6) {
  /* 0x44 = p3; 0x34 = p4; alloc-(p4-x-4-args-tag-0x26) = field-0x38;
   (per-«-0x-8-args-функт; (0x- «- 0x -« 0x-«; per-«-«-in-«-c- ...
   (0x-«-«-«-«-«; alloc 0x2c (tag 0x2e) + FUN-001bd0f0-1 = field-0x30 (renderer!);
   (vtable-0xc-call (args p2 + DAT-0x408360-tag »!=0x-«-arg-«]]; */ }

/* ==== RaceStatus == 5 funcs (vtable-0x459300/0x459374) ==== */
/* 00244ac0 (420B) ENTRY-ctor: base-0020f370 + field-0x38 = vtable-0x459374;
     zero-vecs 0x220; field-0x1c0-0x1c8 = 0; 0x20c = -0.5f; 0x210 = 2.5f;
     RCNT0-clock-store (0x214 = elapsed-ms!);
     per-4-of-field-0x1cc-args (idx-stride-0x10-count-elements): fields-« = 0;
     fields-0x218-0x230 = 0; */
int RaceStatus_ctor_00244ac0(RaceStatus *self) { /* ctor */ }
/* 00244ef0 (2688B) ENTRY-TICK (the-per-checker-of-pkgs-cascada-mux-de-«:
     base-00211490; field-check de-0x3c->0x658-arg (de-args-0x1c0-args-«-arg-share
     fields-« - «-fun-FUN-0020aec0-args-pkgs-shared-cascade-«-.AnchorStyles;
     (de-pkgs: (si-field-0x1c4 != 0-check + args-arg-de-fieldo-0x1c8-arg-count-{ <
     (if-match-de-quant-2-arg (per-rand-a-arg-«-de-«-« (score-checks!); 
    (refresh-parent-de-arg-vtable-0x150-call (arg-fieldo-0x1c4->0x30);
    (Field-0x7f0-arg-check (de-args-«- la-css-set-mode (per-mux-«-пkgs:
        (si-bit6-check + field-«-« + field-«-de-args-0x884-c (per-de-arg-
        els-de pkgs-«- (si-bit-«-...-de-«-«-_t-«-- бага-б-▼-args-ваn-... 
roat-famtial - 0.5-check-c () ¬-ç;
      (si-«-check: de-arg-pkgs-de-«-“-« y-«--я);
       (CAS (é): per-«- CB-per-arg-« (FUN-00245e10 (de-arg-8000-«-«y-vsounds-pack. */
u32 RaceStatus_entryTick_00244ef0(float dt, u64 self) { /* entry-tick */ }
/* 00245e10 (488B) REGISTER-STATE (field-0x20c-arg = -0.7f! */
void RaceStatus_register_00245e10(int self) { /* field-0x20c = 0xbf333333 */ }
/* 00244c70 (164B) ENTRY-DTOR: fields (0x218-arg-release-args-tag-0x3e; 
       (0x230-arg de-0x2dc-args-«-releasing-element (o-arg-«!
       QuadzillaEvent_internal_0020f530 (base-dtor-de-arg-«; */
long RaceStatus_dtor_00244c70(RaceStatus *self, short freeFlag) { /* dtor */ }
/* 00244d20 (452B) ENTRY-CREATE (per-param lname-elements-args): */
u64 RaceStatus_create_00244d20(RaceStatus *self) { /* create */ }

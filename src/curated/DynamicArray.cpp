/* DynamicArray - 40 funcs (UI-slot dispatch + uiarr-pkgs + ui-pack-listen)
 * globals: DAT_00404818 (cfg-table: [4] ui, [0xc] slots; iRam00489038)
 *     fRam0048a1e0 uRam0048a1c0 (+disp) cRam00460f80 iRam00461748
 * vtables: 0x458240 (page-a) 0x458370 (page-b) 0x4583f0 (page-c)
 * mem-tags: 0x42db20/0x42dd60/0x42ddf8 (page-slt) 0x42de30-0x-struct 0x-0-0x-
 *     0x42ec60-slt-tex DARAY-0x-178
 */

/* 0022fcc0 (220B) get-page-list-handler (FUN-00105b30; vtable 0x458240;
     VU0-vec-of-page-trigger (f-0x40-0x140-list; idx-arr-f-0x154);
   DynamicArray-internal-002309a0 (this-f+0x154, count=10, max=100000);
   f-0x-0x-; FUN-00230cb0 (this-f+0x154, 0)) */
void GetPageListHandler_0022fcc0(DynamicArray *self) { /* page-list-handler */ }
/* 0022fe30 (88B) page-init (f-0x30 = param_2; if DAT+0x22c: vptr-0x88-CALL (iRam-
     -0x1c0-idx-idx-1)) */
u64 PageInit_0022fe30(u64 self, u32 p2) { /* page-init */ }
/* 0022fe90 (96B) page-show (f-0x150 = p2; f-0x14c = p2-1-slot via f-0x14c-info-array;
     vptr-0x94/0x74 CALL (child)) */
void PageShow_0022fe90(int self, int p2) { /* page-show */ }
/* 0022ff00 (824B) page-hide-fun (if f-0x180 == 0: switch (f-0x184);
   per-0x-0x-0x-1-FUN-001064b0 (f-0x-0x-0x-0x-f-0x-0x-f-FUN-x-f-f-f-f-0x-f-f;;) else: f-
     -0x184 = 2; f-0x180 = 0; vptr-0x80 CALL (param_2)) */
void PageHideFun_0022ff00(u32 p1, u64 self) { /* page-hide-fun */ }
/* 00230260 (140B) page-move (vptr-0x98/0x94 CALL (-0x-f-0x-0x--0x-f-0x); f-
     -0x150 = p2; f-0x14c = p2-1-slot (via f-0x150-arr)) */
u32 PageMove_00230260(int self, int p2) { /* page-move */ }
/* 00230cf0 (152B) page-obj-ctor (FUN_00230cf0 (param_1) + counter-v-check-vptr-f-f-
     -f-0x-f-0-0x-f-0-0-x- (f-0x-f-f-f-y-f-f-f-f-f-; (FUN-00232930 (this-f-
     -0x-f-0x-0x-0x)))) */
void PageObjCtor_00230cf0(DynamicArray *self) { /* page-obj-ctor */ }
/* 00230d90 (124B) page-obj-dtor (vtable 0x458370; FUN_00231d30 + FUN_00231df0;
     FUN-00232680 (this+0x48, -1); FUN-00105c10 + FUN-00103e70)) */
long PageObjDtor_00230d90(DynamicArray *self, short p2) { /* page-dtor */ }
/* 00230e10 (124B) page-hide-fun-b (FUN_002320e0 (idx); walk f+0x38 + FUN-002326e0)) */
void PageHideFunB_00230e10(int self) { /* page-hide-fun-b */ }
/* 00230e90 (124B) page-show-fun-b (FUN-00232150 (idx); walk f+0x38 + FUN-002326e0-
     -slot-funcx)) */
void PageShowFunB_00230e90(int self) { /* page-show-fun-b */ }
/* 00230f10/00230fa0 (132B x2 page-clear-offslay) (f-0x64 = 0/1; fun-f-0x-show-or-
     -hide-f-FUN-0-0-c-FUN))) */
void PageClearOffs_00230f10(int self) { /* page-clear-offslay */ }
void PageClearOffs_00230fa0(int self) { /* page-clear-offslay-b */ }
/* 00231030 (148B) page-show-fun (walk-f+0x38 (fun-ptr-0x24) + FUN-vptr-check-FUN-
     -f-range (via idx-f-0x-0x——f-x-)) */
void PageShowFun_00231030(u64 self) { /* page-show-fun */ }
/* 002310d0 (148B) page-hide-fun-c (walk-f+0x38 (fun-ptr-0x1c) + F-check-FUN-pl) */
void PageHideFunC_002310d0(u64 self) { /* page-hide-fun-c */ }
/* 00231170 (84B) page-idx-fun-c (walk-f+0x44 (FUN-002322a0; child))) */
void PageIdxFunC_00231170(int self) { /* page-idx-fun-c */ }
/* 002311d0 (216B) page-check-fun-b (walk f+0x44 (FUN_00232310) + Mode; if f-0x0x-
     -0x-0-: FUN-00232310 (idx); else-via-vtable-of-check (fun-range; (walk-f+0x-
     -0x-0x-0x-)) */
void PageCheckFunB_002311d0(int self) { /* page-fun-b */ }
/* 002312b0 (128B) page-idx-update (if f+0x34 != 0; f-0x3c = p2; FUN_00231e80 (idx)
   - f-0x40-idx-f-0x-f; fun-check-f-0x-0x-f-0x-f-0x-f-; FUN_002322a0))) */
void PageIdxUpdate_002312b0(int self, u32 p2) { /* page-idx-update */ }
/* 00231330 (168B) page-id-set (f-0x30 = p2; walk f+0x38 + FUN-f-f-f-f-f-0x-f-))) */
void PageIdSet_00231330(int self, u64 p2) { /* page-id-set */ }
/* 002313e0/002314b0 (196B x2 page-traverse-group-a-b (f-0x40-check - FUN-1-ap-
   -f-0x-; VU0-f-f-f-reak-f-f-f))) */
void PageTraverseGroup_002313e0(int self, long p2) { /* traverser-group-a */ }
void PageTraverseGroup_002314b0(int self, long p2) { /* traverser-group-b */ }
/* 00231580 (112B) page-offset-update (FUN-00231e80 (param_1, p2) - f-0x40-f-0x-
     -f-0x-0-0x07- (f-0x-f-); -f-0x-)) */
void PageOfsUpdate_00231580(u64 self, u64 p2) { /* page-ofs-update */ }
/* 002315f0 (108B) of-page-ctrl-run-fun (f-0x40 = p2; f-0x-f-0- -f-)) */
void PageCtrlRunFun_002315f0(int self, u32 p2) { /* ctrl-run-fun */ }
/* 00231660/00231820 (436B x2 group-idx-wrap (FUN-f-0x-f-0x-0x-f-f-h; (idx mod f-
     -param_2; wrap-mode-mode-check (via f-0x-f-fIn-in-f-0x-f-
   out-of-s)) */
void GroupIdxWrap_00231660(u64 self, int p2) { /* group-idx-wrap */ }
void GroupIdxWrapB_00231820(u64 self, int p2) { /* group-idx-wrap-b */ }
/* 00232930 (64B) obj-init-defaults (walk p1-f-0x-+0x-N (per-f-0x-f-y; f-
     -0x-f -f-0x-)) */
void ObjInitDefaults_00232930(int *p1, int p2) { /* obj-init-defaults */ }
/* 002329d0 (220B) page-obj-ctor-c (FUN-00105b30; vtable 0x4583f0; DynamicArray-
     -internal-00234420 (this+0x24c-count-10-max-100000); defaults (f-0x-0x-)). -
     f-0-0x-FUN-0x; f-0x-f-fun-FN-1-FUN-)))
void PageObjCtor_002329d0(DynamicArray *self) { /* page-obj-ctor-c */ }
/* 00232ab0 (372B) page-obj-dtor-c (vtable 0x4583f0; walk f-0xf-0-f-f-0x-f-0x- (f-
     -0x-f-FUN-f-0x-)); -FUN-002ef240 (f-0x-0x-0x-f); (FUN-49) */
long PageObjDtor_00232ab0(DynamicArray *self, short p2) { /* page-obj-dtor-c */ }
/* 00233230 (480B) page-load-icon (FUN-001039d0 (0x42deb0, pos-f-f-f; if-f-0xf-
     -f-0-0x-FUN-0x-pos-pos-swap-f-f-f-f-f-0x-.
    -param_2: per-idx-f-0-x (FUN-00103c20 (param_1-_slot) - (IDX-check-f-f-f-x-FUN-depend-
     -param_2-''; FUN-002344e0-f-f-0x-0x-f-f-f-x-FUN-mode-P))) */
u32 PageLoadIcon_00233230(u64 self, u64 p2, u32 p3) { /* page-load-icon */ }
/* 00233410 (172B) page-check-icon-fun (per-vptr-0x-focus-fun (FAIL-fast-arg-check
     -f-f-FUN-0010')); -f-  - (0x-f-0x-f-0x-0x-0x-)) */
u32 PageCheckIconFun_00233410(int self, u32 p2) { /* icon-fun */ }
/* 002334c0 (376B) page-show-fun-idx-0x-f (walk f-0x-f-0x; (fun-f-f-f-pos-idx
     -f-mode-idx))
    walk f-0x-f-0x-0x-f-; FUN-002ef240 (f-0xf-x-idx-f);
    if f-0-f-0x-f-f-idx -idx-f-y-y-f-x-x- -f) */
void PageShowFunIdx_002334c0(u64 self) { /* page-show-fun-idx */ }
/* 00233640 (196B) page-prechecks-fun-c (walk f-0xf-0x-f-f-f-f-f-f-0x-f-x-)); */
void PagePrechecksFunC_00233640(int self) { /* prechecks-fun-c */ }
/* 00233710 (196B) page-idx-fun-c (walk-f-0x-f-f-0x-f-idx-via (FUN-002344e0 + FUN-
     -check-f-x-f); (FUN-index-(f-0x-f-FUN-y-)) */
void PageIdxFunC_00233710(int self, int p2) { /* page-idx2 */ }
/* 002337e0 (256B) page-arr-idx-check-FUN-c (per-FUN-vptr-0x-f-0x-f-y-y-f-FUN-a;
     walk-f-0xf-f-f-y-y-f-f-x-FUN-y-f-f-x-FUN-range-f-f-0x-;
     FUN-002344e0-f-f-f-x-check-FUN; FUN-y-f-f-f-f-f-y-f-x-f-x-f-FUN--fun)) */
void PageArrIdxCheckFunC_002337e0(u64 self, int p2) { /* page-arr-idx-check */ }
/* 002338e0/002339b0 (196B + 292B same FUN-checks as 0x0036f6b0-with-de-pho
     -param_2-idx-f-f-y-y-x-));* */
void PageArrIdxCheckFunC2_002338e0(int self, int p2) { /* page-arr-idx-check-2 */ }
void PageArrIdxCheckFunC3_002339b0(int self, int p2) { /* page-arr-idx-check-3 */ }
/* 00233ae0/00233ba0 (188B + 244B same-idx-f-f-0x-y-f-f-f-f-f-y-y-y-f-f-f-f-f-f-
     f-f-f-y-y-mode-check-FUN-to-f-f-y-y-y-f-f-y-f-f-y-y-f-f-x)) */
void PageArrIdxCheckFunC4_00233ae0(QuadzillaUIPages *self, int p2, u64 p3) { /* page-arr-idx-check-4 */ }
void PageArrIdxCheckFunC5_00233ba0(int self, int p2, u64 p3) { /* page-arr-idx-check-5 */ }
/* 00233ca0 (52B) page-index-check (FUN-002344e0 (f-0x-0x-f-x-f-y-f-y-f-)) */
void PageIndexCheck_00233ca0(QuadzillaUIPages *self, u64 p2, u64 p3) { /* page-index-check */ }
/* 00233ce0 (280B) page-idx-check-2 (same idx-check-FUN2 (f-0x-f-f-0x-f-)
     walk-f-stack-check-f-y-idx-range (FUN-00103e30 (via param_2-idx-f-f-y-checki-f-x);
     fun-end-f-FUN-v-f-0-); VU0-mode-WORD-check (via FUN-v-f-f-y-y-y-x-))
    vptr-CALL-check-tbl-arr-f-f-0x-f-0x-FUN-of-0x-0x-0x-0x-)) */
void PageIdxCheck2_00233ce0(QuadzillaUIPages *self, int p2, u64 p3, int p4) { /* page-index-check-2 */ }
/* 00233e00 (208B) page-index-check-3 (mode-check-f-f-y-y-f-f-f-y-f-f-x-FUN))
    f-f-+0x-0x-0x-f-x-FUN))
    walk- (via f-0x-f-0x-0x-0x-idx- (pos-FUN-y-y-f-x-FUN-id-check-FUN-arr-f-f-0x-)) */
void PageIndexCheck3_00233e00(QuadzillaUIPages *self, int p2) { /* page-index-check-3 */ }
/* 00233e00-idx-fsell-analytics-mode-id (if-mode-0 -f-f-f-pos-idx - -f-0x-))
    (via FUN-f-0x-f))
void PageIndexCheck4_00233ed0(QuadzillaUIPages *self, u32 p2) { /* page-index-check-4 */ } */
/* 00233ed0 (40B) page-check-cb (### mode-check-f-f-y; (f-f-0x:-f-f-f-x-)-)) */
u32 PageCheckCb_00233ed0(QuadzillaUIPages *self, int p2) { /* page-check-cb */ }
/* 00233f00 (84B) page-fun-index-check (FUN-002344e0 (f-0x-0x-0x-0x-0x-0x-f-f-f-x
     -))
    walk-f-f-f-f-f-fy-f-y-y-pos-swap-f-y-f-x-;
    FUN-vptr-f-f-f-f-y-f-f-y-y-f-y-f-x))) */
void PageCheckIdxFun_00233f00(int self, u64 p2) { /* page-fun-index-check */ }
/* 00233f60 (84B) page-check-fun-idx (same as above via f-0x-0x-0x-0x-)) */
void PageCheckFunIdx_00233f60(QuadzillaUIPages *self, u64 p2) { /* page-check-fun-idx */ }
/* 00233fc0 (88B) page-idx-off-id-check (same-check (FUN-FUN - -0x-y-f-f-)) */
u32 PageIdxOfsIdCheck_00233fc0(int self, u64 p2, u64 p3, u64 p4) { /* page-idx-alloc */ }
/* 00234020 (80B) page-check-fun-pos-check (check-fun-of-idx (via FUN-00103f20 (f-0x-
     -0x-idx; check-v-ptr-0x-f-p-pos-x-f-FUN-Computer-mode-idx (FUN-f-FUN-f-f-)
     Dp-f-f-f-y-y-f-x-x-x)) */
void PagePosCheck_00234020(u64 self) { /* page-pos-check */ }
/* 002343b0 (44B) idx-create-fun (FUN-001d2b10 (param_1-f-0x-f-f-fxd-py-FDA-0-FUN-;
     return-create));) */
u32 IdxCreateFun_002343b0(int param_1) { /* idx-create-fun */ }

/* 0022fda0 (136B) UI-listen-dtor (vtable 0x458240; if-f-0x144 != 0: FUN-00103df0
     (child, 0x42db20, 0x42) + FUN-00230a00 (f-0x-f-f; return child) */
void UiListenDtor_0022fda0(DynamicArray *self, short p2) { /* ui-listen-dtor */ }
/* 002302f0 (456B) ui-listen-icon-create (FUN-001412c0 + Parameterblocks-internal-
     -00141630/d-as (0x42db60/0x42db80-f-0x-f-f-f-f-x-f-f; walk-f+F-f-f-y-y-f-f-x-
     -x-FUN-; FUN-002344e0-y-f-y-y-f)) */
void UbeListenIconCreate_002302f0(u64 self) { /* ui-listen-icon-create */ }
/* 00232c30 (1512B) ui-page-obj-create (f-0x234 = p4; cfg+0x-f-0-0x-f-; f-0x-f-
     -Vac-f-check-buf (FUN-001412c0 + FUN-001039d0 (0x42dd60); FUN-VU0-f-f-f-f-y-y-f-
     -f-f-y-y-f-f-y-f-x-y-y-x-FUN))
   walk-f+0x-f-0x-0x-f-f-f-y-y-f-y-y-f-f-y-y-f-f-f-f-y-y-f-y-y-f-f-y-f-f-y-y-f-y-
     -f-f-f-y-y-f-y-y-f-f-y-);) */
void UiPageObjCreate_00232c30(u64 self, u64 p2, u64 p3, u32 p4) { /* ui-page-obj-create */ }

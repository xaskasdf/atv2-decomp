/* QuadzillaRiderImpactSoundEmitter - 33 funcs (rider-state-sound + impact-sound)
 * globals: DAT_00404818 (cfg table; [0xa6]-race-ctx [0xa7AMED-1+];
 *     uRam00462d40 uRam00462d28 uRam00462d50)
 * constants: 0x3f800000 = 1.0; 0x3e800000 = 0.25 (counter-v disability); 0x3c000000 =
 *     0.0078125 (anim-normal)
 */

/* 002cb1f0 (648B) rider-state-fun (if f+0x208 == 0: f+0x228 - f+0x218-mode-checks
     (0.0-f-0x-f); if f+0x204 > 0.1: f-0x22c (or FINAL) -FUN-002cba60 - 0x-f-0;
   -f-0x-f-0x-f-0-f-f-FUN-002cb5c0 (f-0x-f-f-0-)) */
void RiderStateFun_002cb1f0(float dt, u64 self) { /* rider-state-fun */ }
/* 002cb480 (312B) impact-step (switch on f+0x20c == 8 or speed-threshold (f-0x-f-f
     -0-0-0-0x-0x-0x-0 - f-0x-f-f-)) - FUN-002c9b00 + FUN-00151b90 - FUN-002cb8e0
     (FUN-args); f-0x210 = 5) */
void RiderImpactSound_002cb480(u64 self) { /* impact-sound- */ }
/* 002cb5c0 (76B) transition-fall (f-0x20c = 7; FUN-00151b90 (idx); FUN-002cb8e0 (0);
     0x-f-0x-f-1) */
void TransitionFall_002cb5c0(u64 self) { /* transition-fall */ }
void RiderBreak_002cb610(u64 self) { /* ptr-break (f-0x20c = 1) */ }
void RiderDisplaceSound_002cb670(u64 self) { /* ptr-displace (f-0x20c = 5) */ }
void RiderGroundSound_002cb6d0(u64 self) { /* ptr-ground (f-0x20c = 6) */ }
void RiderFreeWalk_002cb730(u64 self) { /* ptr-free-walk (f-0x20c = 8) */ }
/* 002cb790 (236B) rider-notify-change (FUN-001c15b0 + FUN-pv-0-f-f-f-f -FUN-002cb
     6d0/670/610 (idx-strength-check + f-0x-f-idx) -f-0x-const))
void RiderNotify_002cb790(u64 self) { /* rider-notify */ } */
void RiderNotify_002cb790(u64 self) { /* rider-notify */ }
/* 002cb880 (84B) rider-end-listen (FUN-001c1a50; f-0x-f-c-0-x-0x-c) */
void RiderEndListen_002cb880(u64 self) { /* rider-end-listen */ }
/* 002cb8e0 (196B) rider-event-set (if f+0x230 == 0: FUN-001c15b0; if p3 == 0: vptr-
     0x8c-CALL (param_1); FUN-001c15c0 (param_1, p2, 1) + bit-adj (f-0x-f-f-f-f-x-c
     ); bit-adj (f-0x-f-0-0-x-f-f-f)-flag-adj (f-0x-f-f-x-f-f-y-f-f-x)) */
u32 RiderEventSetup_002cb8e0(u64 self, u64 p2, long p3) { /* event-setup */ }
/* 002cb9b0 (216B) rider-obj-ctor (FUN-001c0ef0 (param_1) + array-init 4 arr-arr
     (f-0x-f-0x-0x-FUN_) */
int RiderObjCtor_002cb9b0(u64 child) { /* rider-ctor */ }
/* 002cba90 (184B) rider-obj-dtor (vtable 0x45e350; if f-0x-f-0-x-; FUN-00103f20 x4
   (f-0x-f-); FUN-001c1110 + FUN-00103e70)) */
long RiderObjDtor_002cba90(long self, short p2) { /* rider-dtor */ }
/* 002cbb50 (92B) rider-song-listen (FUN-001c1170 (0x41a00000, 0x42c80000, param_1,
     buf, 0x4a9120, 0x4a9120, 0x22) + FUN-002cbc20 (param_1)) */
void RiderSongListen_002cbb50(u64 child) { /* song-listen */ }
/* 002cbbb0 (100B) rider-load-sound-track - walk-sound-arr (FUN-002c9c50 x4 (f-0x-
     +0x-; load-sound-f-0x-0x-0-0x-FUN) */
void RiderLoadSound_002cbbb0(u64 child) { /* load-sound */ }
/* 002cbc20 (1092B) rider-song-attach-handler (FUN-001412c0 + Parameterblocks-table
   (0x439090 + 0x4390a8/0x4390b0-0xb2) + FUN-001039d0 (0x4390b8 / 0x4390e0/0x4390e8/
     0x4390f0; walk-handler (via FUN-00151b90 tweens) - per-FUN-001c15c0 + FUN-vptr-CHECK;
     0x82 - f+0x23c-const-check-f-f-f-f-)) */
void RiderSongAttach_002cbc20(u64 self) { /* rider-song-attach */ }
/* 002cc070/002cc130/002cc1f0 (180B x2 array-checks (FUN-0036e7a0 * 4.656613e-10 %
     f+0x-f-0-0x; FUN-001cc1f0) (f-0xf-f-f-FUN-c))) */
void PlayMissSound_002cc070(u64 child) { /* play-miss-0 */ }
void PlayMissSound2_002cc130(u64 child) { /* play-miss-1 */ }
void PlayMissSound3_002cc1f0(u64 child) { /* play-miss-2 */ }
/* 002cc2b0 (52B) ptr-end-upd (FUN-002ce310 (f+0x228) + ContainerQueue-internal-
     _002cc370)) */
void PtrEndUpd_002cc2b0(u64 child) { /* end-upd */ }
/* 002cc2f0 (40B) ptr-end (if f+0x23c != 0: FUN-002cc370)) */
void PtrEnd_002cc2f0(int child) { /* ptr-end */ }
/* 002cc320 (68B) ptr-notify-cb (FUN-001c15b0_check (FUN-00106370; check-fun-F)) */
void PtrNotify_002cc320(int child) { /* ptr-notify-cb */ }
/* 002cc370 (184B) ptr-fun-xformed (FUN-001c15b0-and-check (f-0x-f-f -f-0)_ */
void PtrFunXformed(u32 p1, u64 child) { /* ptr-fun-xformed */ }
/* 002cc430 (296B) rider-ar-obj-ctor (FUN-001c0ef0 (param_1) + array-obj-defaults
     (f-0x-f-0x-f-x) + ContainerList-internal-00151a10 x2))) */
int RiderArObjCtor_002cc430(u64 child) { /* rider-ar-ctor */ }
/* 002cc560 (224B) rider-ar-obj-dtor (vtable 0x45e2b0; if-f-0x-0-free-FUN-vptr-CALL
     (via idx-f-0x-f); (FUN-00103f20 x6))) */
long RiderArObjDtor_002cc560(long self, short p2) { /* rider-ar-dtor */ }
/* 002cc640 (280B) rider-song-track-check (FUN-001c1170 (0x41f00000, 0x42c80000,
   param_2)); FUN-002cc7d0 (param_2, p4); bit-adj (f-0x-f-f-x-); f+0x-0x-
   -0x-1)  */
void RiderSongTrackCheck_002cc640(float dt, u64 self, u32 p3, u64 p4) { /* song-track-check */ }
/* 002cc760 (104B) rider-song-check-fun (FUN-002c9c50 per-arr-f-0x-f-f-f-f-y-f-f-f-
     -y-f-y-y-y-f-y-f-f);) */
void RiderSongCheckFun_002cc760(u64 child) { /* rider-song-fun */ }
/* 002cc7d0 (332B) rider-song-str-cmp (FUN-002c9ba0 x6 (f-0x-f-x-f-f-f-f-f-x-thr
     -y-f-f-y-f-f-f-f-f-f-y-y-y-f-f-y-f-f-y-y-f-y-f);) */
void RiderSongStrCmp_002cc7d0(u64 child, u64 param_2) { /* rider-song-cmp */ }
/* 002cc920 (824B) rider-slot-alloc (FUN-002c99c50 + partic-tbl (per-FUN); FUN-_
     _0014870 (pos-swap); if arg3 == 4: FUN-0036e7a0 * 4.656613e-10 (f-0x-0x-x-0
     ; FUN-001cc070 and-GU-check-FUN)) */
/* 002ccc60 (300B) rider-notify-check-cb (FUN-002ccd90 (param_2+f+0x-f-0x-f-));
     if f-0x-f- -check-y-f-y-y-y-f-f-f-f-0-)-)) */
void RiderNotifyCheckCb_002ccc60(u32 p1, u64 child) { /* rider-notify-cb */ }
/* 002ccd90 (48B) rider-song-str-cmp-b (FUN-002ce2b0 (param_1->f+0x-f-0x-f-x-));
     VU0-check (via param_1-f-f-f-x-x-x));) */
void RiderSongStrCmpB(u32 p1, u64 child) { /* rider-song-cmp-b */ }
/* 002ccdc0 (200B) rider-song-fun (FUN-001c15b0_and-check (FUN-args); f-0x-f-f-f
     -0x-0x-)) */
void RiderSongFun(u32 p1, u64 child) { /* rider-song-fun */ }
/* 002cce90 (124B) rider-song-neighbor-alloc-create (FUN-001c0ef0 (param_1);
     FUN-001519e0-f-f-f-FUN; return child) */
void RiderSongNeighborCreate(u32 p1, u64 child) { /* rider-song-neighbor-create */ }
/* 002ccf10 (124B) rider-song-neighbor-dtor (vtable 0x45e214-and-check-FUN-args);
     VU0-of-) */
void RiderSongNeighborDtor(long self, short p2) { /* neighbor-dtor */ }
/* 002ccf90 (332B) rider-song-str-cmp-c (same shape as 0x002ccdf0) */
void RiderSongStrCmp2(u32 p1, u64 child) { /* rider-song-cmp-2 */ }

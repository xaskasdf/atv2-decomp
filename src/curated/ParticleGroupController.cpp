/* ParticleGroupController - 16 funcs (pgc + QuadzillaEvent scene_mgr)
 * globals: DAT_00404818 (cfg table; [0xa6]=race-ctx, [0xa8/0xa9], [0xb5-0xb7],
 *     [0xb9]=stream) iRam00489038 uRam004a2440 iRam00499038 sema 0x4aec38/0x4aec40
 * vtables: 0x4575a0/0x4573e0/0x457454 (pgc) 0x457620 (event)
 * mem-tags: 0x42b5a0 (scene) 0x42b5c0/0x2c8/0x2d0/0x2d8/0x2e8
 */

/* 0020ee00 (12B) sets-consumer (p2+f+0x5c = p1) */
u64 PGC_setConsumer_0020ee00(u32 p1, u64 p2) { /* set-consumer */ }
/* 0020f2c0 (72B) take-consumer (FUN-00218240 (f+0x30); FUN-00166950 (obj); f+0x50++) */
void PGC_takeConsumer_0020f2c0(int self, u64 obj) { /* take-consumer */ }
/* 0020f310 (88B) set-speed (max (f+0x60, p1); f+0x68 = fVar * 0.5;
     f+0x64 = (p2 - f+0x58) / f+0x68) */
void PGC_setSpeed_0020f310(float p1, float p2, int self) { /* set-speed */ }
/* 0020f370 (444B) base-object-ctor (FUN-00105b30; vtables 0x4573e0 + 0x457454;
     VU0-zero f+0x110 + f+0x1b0; clear fields 0x30-0x1c4; defaults: 0x17c = 6;
     0x180 = 4; 0x16c = 1; 0x1a0 = 0x41700000; 190 (0x190) = 0x41400000) */
u64 PGCBaseCtor_0020f370(BaseObject *self) { /* base-ctor */ }
/* 00210980 (212B) check-minimal-start (if cfg+0x298->+0x5c bit0 NOT set AND bit7 (0x80)
     NOT set AND f+0x154 == 0: if cfg+0x298->+0x7d8 != 0 (network): FUN-00306bf0;
     FUN-00217bb0; FUN-001d3e20/001d3eb0 (f+0x120, 500); FUN-001f4d80 (f+0x54, 5
     ..); vptr-0x38 CALL (0); return 1) */
u32 PGCMinimalStart_00210980(u64 self) { /* check-minimal-start */ }
/* 00210a60 (704B) race-obj-take-down (RaceStatus-internal-00247e90 (f+0x30);
     walk linked-list f+0x30->+0x34 (per-rider f+0x1e0): vptr-CALL-0xa0 (race-driver
     f+0x150->+0x264->+0x168; f+0x884->+0x4->+0x168); if cfg+0x298->+0x7d8 == 0
     (offline): per-idx (f+0x64 count at f+0x40->+0x88): bit1 |= 2 (f+0xcc) per-f+0x64;
   FUN-00214400 (self, -1); vptr-0xe8 CALL (self, 0); if-bit14 (0x4000) NOT set (f+
   0x30->+0x5c): per-rider reindex f+0x30-rank; FUN-00248a00 (f+0x30); cleanup f+
   0xc0->+0x174 array (4 slots, vptr-CALL-0x8 (idx, 0)); FUN-002e4ef0 if f+0x30->
     +0x84; FUN_00248530; reset 0x154/0x158/0x15c/0x160; if network && cfg+0x298->
     +0x79c: FUN-00307090; FUN-002ef600 (f+0xc0)) */
u32 PGCTakeDown_00210a60(u64 self) { /* race-obj-take-down */ }

/* ==== A: QuadzillaEvent dtor + updates ==== */
/* 0020ed60 (148B) event-dtor (vtable 0x457620; FUN-00103df0 (f+0x44, 0x42b5a0,
     0x109); FUN-00103f20 (f+0x38); FUN-00105c10) */
long EventDtor_0020ed60(ParticleGroupController *self, short p2) { /* event-dtor */ }
/* 0020ee10 (1192B) event-update (fade-in/out per f+0x60 vs f+0x68 (fade-target):
     f-0x64 fader (min 0.0, max 1.0); if f+0x44 == 0 alloc pool 8*n (FUN-00103c20);
     per-ring (f+0x48 entries) accumulate; spawn per-fade (FUN-00166970, FUN-00218320/
     002182c0 pod-management via seed at iRam00461748 (b17 + b16*60 + b15*360 +
     b13*86400; FUN-0036e788/0036e7a0 × 4.656613e-10); per-idx-tree (f+0x4c ring-back);
   FUN-001064b0) */
void EventUpdate_0020ee10(float dt, u64 self) { /* event-update */ }

/* ==== B: waygate-slt (0x0020f530..0x0020f780) ==== */
/* 0020f530 (584B) waygate-dtor (vtables 0x4573e0 + 0x457454;
   FUNC: FUN-001cdbd0 (cfg+0xa9); cfg[0xa8] = 0; free per-child vptr-CALL-0x10?
     (f+0xb4); FUN-00173ad0 (cfg+0x0); FUN-00215400 (this, f+0x84); vptr-CALL-0x84
     (cfg+0xb5/0xb6/0xb7, 0); vptr-CALL-0x18 (cfg<0>); free per-slot-allocs (f+0x8c
     via FUN-00103df0, 4 slots); iRam00499038; if cfg+0xa6+0x7d8: FUN-003071a0 +
     FUN-00305c40 (cfg+0xb9); if f+0x1a4 != 0: vptr-CALL-0x10 (child+8); FUNC-001a4f50
     (f+0x1a8, 1); FUN-00105c10 + FUN-00103e70) */
long WaygateDtor_0020f530(waygate_slt *self, short p2) { /* waygate-dtor */ }
/* 0020f780 (4600B) waygate-init (cfg[0x8c] = 1; cfg+0xa6+0x7d8 check; semaphores
     WaitSema/SignalSema (uRam004aec30/0x4aec40) if mode is 1/2; f+0x84 = cfg+0xa6->
     +0x10; per-callback-steering (per-participant riders): at cfg+0xa6+0x554; cfg+
     0xa6+0x1920/0x1924; FUN-0036e7a0; FUN-00103fa0/00106230; FUN-001039d0 (0x406360,
     cfg+0xa6+0x584); FUN-0021cbf0; track-mod-check per cfg+0x42b5c0/0x42b5c8 ->
     s_tracks_Tracks{A,B}_00406470/0x406580; FUN-00103e30 (0x680, 0x272) + FUN-00209460
     (f+0x3c world); cfg[0xa8] = f+0x3c; Fun-001bab60 (if alloc 0x402c);
     FUN-00214850; FUN-00214400; FUN-0020e780; FUN-002ff570/002ff360/002ff740/002ff7b0
     (custom FX switches);
     per-callback-vptr-0xec/0xfc/0x100 CALL; FUN-001e0d10 (cfg, 8/9/10);
     QuadzillaEvent-internal-00210d20; QuadzillaSettings-internal-0021db50/0021f680;
     QuadzillaEvent-internal-002144e0 (f+0x84); FUN-00103e30 (0x120, 0x2de) + FUN-
     00326bb0 (f+0x1a4; DynamicRayCollisionObject-internal-00326f00; 0x41200000/
     0x447a0000 defaults);
     FUN-00103e30 (0x30, 0x2e9) + SearchPlacement-internal-001a4eb0 + FUN-001a4ff0
     (f+0x1a8);
     FUN-00103e30 (0xe8, 0x2f4) + RaceStatus-internal-00247570 + FUN-002477d0 (f+
     0x30 race);
     per-cfg-mode (cfg+0xa6+0x4): set f+0x30-flags/0x4c/0x60/0x8c/0x94/0x98/0xac/0xb4/
   0xe4 (per-1/2/3/5/7-11);
     FUN-0021d9f0 (cfg+0xa6) -> 0xa0000 / idx; SimpleVCR-internal-001ce530 per-VCR-
     idx (cfg+0xa6+0x1f6 slot) with FUN-001ce1a0 (f+0x64 slots);
     vptr-CALL-0x10c/0xf8/0x104/0xe8 CALL; cfg[0x48] = 0;
     FUN-00103e30 (0x90, 0x3c9) + FUN-001d3a40 + VideoFXManager-internal-001d3b90/
     001d3d20 (f+0x120); FUN-0020e350/FUN-0020e010 per world-slot...
     FUN-00103e30 (0x60, 0x3df) + FUN-00151100/00151250 (f+0xbc);
     FUN-00103e30 (0x3c8, 0x3e4) + FUN-002ebc40 (f+0xc0) + QuadzillaOverlayManager-
     internal-002ec310;
     iRam00489038+0x2c = 0; FUN-001f6590 (f+0x40); FUN-002148c0;
     if world->+0x658: FUN-00103e30 (0x70, 0x41b) + FUN-0020eca0 (f+0x198);
     FUN-0020ee00 (world->+0x670, f+0x198); FUN-0020f2c0 per-consumer;
     vptr-CALL-0x11c (self, 1); FUN-003319f0 (i+0x560, world+0x188c/0x1890);
     if network: per-recv (signal/sema); FUN-00305c80/00305dd0/00306f20 (cfg+0xb9);
     f+0x164 = 0; FUN-00397410 (f+0x18c) + off-by-40000; FUN-00304630 + FUN-
     0039b2e8 (cfg+0xb9)) */
int WaygateInit_0020f780(int self) { /* waygate-init */ }

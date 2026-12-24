/* TagEvent - 13 funcs (tag (you-are-it) event mode logic)
 * globals: DAT_00404818 (+0x298 event-screen +0x10/0x67b names, +0x29c manager
 *     +0xc0 -> obj+0x4c radar), iRam00488f38/REG_RCNT0 clock (* 0.0017361111),
 *     fRam004a7b60-0xb8 (chase consts), s_You_are_it__0042f9d8, 0x42f9c0/0x42f9
 *     f0 (msg-tags), 0x42fa08/0x42fa20 (spawn-args)
 * constants: 0.01745329 deg2rad, 0x43b40000 = 360.0, 0x42200000 = 40.0
 * fields: f+0x3c event-ctx, +0xc0 roster, +0x1c0 chaser, +0x1c4 target, +0x1c8
 *     target-idx, +0x220-0x22c (chase-pos), +0x230 model, +0x1a4 timer
 * helpers: FUN-00362de0/00362e28 (REG_RCNT0 clock), CollisionObject_internal_
 *     00120360/00120220 (col-links), FUN-0020bd20 (fan-swap), FUN-002e2cf0
 *     (radar-msg), FUN-0036e7a0 (rand), FUN-0012b550 (roll-quat), FUN-00169b60
 *     (ray-check), FUN-00165af0/0016ac10 (model-pos), FUN-003694d8 (angle-wrap),
 *     FUN-001039d0 (mem-init), FUN-0016f540/0016f780 (PhysicsObject base),
 *     FUN-00170ca0, FUN-00214ec0/0020bae0, FUN-001f9e90/001f9f60, FUN-00216260/
 *     00215460/00215de0, FUN-0036dd98 (line-draw)
 */

/* 00246000 (776B) TagPass (clock-stamp f+0x214; slot-merge (+0x1d4 vs +0x1cc max
     ); chaser+0x38 = 1; racer vptr+0x98; CollisionObject_internal_00120360 (unlink
     col-objs); target+0x9ec vptr+0x9c; chaser+0x1a0 = 0; chaser+0xf4 sub vptr+
     0x20; fan-swap; target+0x178 +0x68/0x70 reset; f+0x1c4 = 0; walk 4 roster+
     0x250 widgets (child+0x2c vptr+8 (0)); if arg-2: radar-msg (names via +0x67b
     + arg-3 second-msg)) */
void TagEvent_TagPass_00246000(int self, long p2, long p3) { }
/* 00246310 (496B) TagClaim (f+0x1c4 = arg-2 target; f+0x1c8 = arg-3 idx; target+
     0x9ec vptr+0xa0; fan-swap (chaser/target); CollisionObject_internal_00120220
     (link cols); f+0x230-obj vptr+0x1c (0); walk roster widgets reset; radar-msg
     ("You are it!" 0x42f9d8 + target-name 0x42f9f0); target+0x178 +0x70 = +0x60 +
     +0xa0, +0x68 = -5.0e-5 (0xbeae147b)) */
void TagEvent_TagClaim_00246310(int self, int p2, u64 p3) { }
/* 00246500 (1772B) TagAITick (if chaser+0x1a4 > 0: ray-march 18 dirs (rand start,
     20-deg steps, FUN-0012b550 quat, dist 300): FUN-00169b60 (ray-check via
     event-ctx +0x400 tmap) -> nearest hit (< 300): chase-dir (VU0 normalize +
     mid-vec vs fRam-004a7b80-8 consts); flee-vec (rand +-40 clamps) -> racer+0x270
     -8 vel; else (no-hit): teleport (f+0x220-pos + dist 10.0, vptr+0x7c)); racer
     vptr+0x98 (1)) */
void TagEvent_TagAITick_00246500(int self) { }
/* 00246bf0 (84B) SetMode (FUN-00214ec0 base; player-count > 2: mode 4 else 2;
     FUN-0020bae0 (event-ctx, 1, mode)); return 1) */
u32 TagEvent_SetMode_00246bf0(int self) { }
/* 00246c50 (60B) Ctor (FUN-0016f540 base; vtable 0x459280 at obj+8; f+0x1a0/0x1a4
     = 0) */
u64 TagEvent::TagEvent() { }
/* 00246c90 (268B) SpawnChaser (PhysicsObject_internal_0016f780 (spawn (3 quats,
     args 0x42fa08))); fail -> 0; else vptr+0x74 (config (10.0, 1.0, 2.0, 0, 0,
     0.2, 0, 1.0)); child+0xec->+0x4c = 0 +0x74 = 1; f+0x3c = 0; f+0x184 = 10.0) */
u64 TagEvent_SpawnChaser_00246c90(u64 self, u64 *p2, u64 *p3, u64 *p4, u64 p5, u64 p6, u64 p7) { }
/* 00246da0 (288B) Tick (FUN-00170ca0 base; if roster+0xc0 and racer+0x1c8:
     FUN-00199cd0 (water-sound at racer+0x60-6c); if racer+0x64 <= +100-pos + 1.0:
     f+0x1a4 += dt; if f+0x1a0 and > 2.5: TagPass (mgr, 1, 0x42fa20) + timer 0;
     if > 5.0: TagAITick + timer 0; else timer = 0); return 1) */
u32 TagEvent::Tick(float dt, int self) { }
/* 00246ec0 (516B) FanAlign (delta = target (+0x3a4->+0x520-0x52c * 128.0) - racer
     pos (f+0xe0->+0x60-0x64); normalize (fallback fRam-004a7b60-8); racer +0x270-
     8 = dir * 170.4714 (+112.152245 y); racer vptr+0x98 (1)) */
void TagEvent_FanAlign_00246ec0(int self, int p2) { }
/* 002470d0 (96B) Cleanup (chaser vptr+0x18; FUN-001f9e90 (release f+0x40); roster
     +0xe8-obj vptr+0x78 (0, -1); FUN-00216260 base) */
void TagEvent_Cleanup_002470d0(u64 self) { }
/* 00247130 (48B) Respawn (FUN-001f9f60 (f+0x40); FUN-00215460 base) */
void TagEvent_Respawn_00247130(u64 self) { }
/* 00247160 (480B) DrawSegments (same as Gas_and_Brake 00220e70 with roster+
     0x250-arr and f+0x218 line-arr: FUN-0036dd98 (0x2fa120/0x2fa200 colors),
     rank-assign (f+0x40->+0x34 fans +0x104), walk roster+0x174 slots reset) */
void TagEvent_DrawSegments_00247160(int self) { }
/* 002474a0 (60B) RespawnAlt (DrawSegments; FUN-00215de0 base) */
void TagEvent_RespawnAlt_002474a0(u64 self, u64 p2) { }
/* 002474e0 (96B) dtor (vtable 0x459280; FUN-0016f6f0 base; free-arg) */
long TagEvent::TagEventDelThis(short free) { }

/* Gas_and_Brake - 7 funcs (gas/brake trample-plot for quad physics)
 * globals: DAT_00404818 (cfg: +0x298 event-screen +0x10 count), uRam004a76f0-
 *     fc (static default quat), aiStack (0.7853982 = PI/4, 2.0)
 * helpers: FUN_0036dd98 (line-draw), FUN_00220b50/00216490/00216260/00215de0/
 *     002162d0 (CameraChain base-tick), FUN_001f9e90 (release-model), FUN_00106
 *     230 (base), FUN_00105b30/00105c10 (PhysicsResponse), FUN_00103e70 free
 * vtable: 0x457db0
 */

/* 00220e70 (432B) DrawSegments (FUN-0036dd98 (f+0x1e0 arr-head, seg-count, 4,
     0x220100 start-color); walk event-screen+0x10 count: segment-change ->
     FUN-0036dd98 (head+i, seg-len, 4, 0x2fa120) alt-color; walk heads: fetch
     fan at event-screen+0x44(+0x34 base) -> set +0x28 = fan-count; walk f+0xc0
     arr 4 slots +0x174: child vptr+8 (child, 0) reset) */
void Gas_and_Brake::DrawSegments(int self) { }
/* 00221020 (180B) RenderTick (param-4==0: fan-slot (f+0x1e4+) = -2 (off);
     else: walk +0x3e fans sum weights -> FUN-00220b50 (sum*param_1) line-green;
     FUN-00216490 base) */
void Gas_and_Brake::RenderTick(float dt, u64 p2, u64 p3, long p4) { }
/* 002210e0 (76B) Cleanup (FUN-001f9e90 release; child-obj (f+0xc0 -> +0xe8)
     vptr+0x78 (0, -1); FUN-00216260 base) */
void Gas_and_Brake::Cleanup(u64 self) { }
/* 00221130 (60B) Respawn (DrawSegments self; FUN_00215de0 base) */
void Gas_and_Brake::Respawn(u64 self, u64 p2) { }
/* 00221200 (104B) ctor (FUN-00105b30 base; vtable 0x457db0; VU0-zero sqc2 f+40;
     copy quat from uRam004a76f0-0xfc; f+0x50 = 0.7853982, 0x54 = 2.0, 0x58/5c
     = 0) */
Gas_and_Brake::Gas_and_Brake() { }
/* 00221270 (96B) dtor (vtable; FUN_00105c10 base) */
long Gas_and_Brake::~Gas_and_Brake(short free) { }
/* 002212d0 (24B) Config (f+0x30 = p4; copy p5 quat into f+0x40-4c; f+0x50 =
     p1; f+0x54 = p2; FUN-00106230 base) */
void Gas_and_Brake::Config(u32 p1, u32 p2, int self, u32 p4, u32 *p5) { }

/* DropGateAction - 4 funcs (droppable-gate collision action: set-gate + reset)
 * globals: auRam004a7700 (static drop-axis quat)
 * helpers: FUN_00105b30/00105c10/00106230 (PhysicsResponse base),
 *     FUN_00165fc0 (apply-gate-drop), FUN_00103e70 free
 * vtable: 0x457d30
 */

/* 00221370 (56B) Reset (FUN_00165fc0 (-f+0x5c, f+0x30, f+0x40) drop-back;
     f+0x5c = 0) */
void DropGateAction::Reset(int self) { }
/* 002213b0 (92B) ctor (FUN_00105b30 base; vtable 0x457d30; VU0-zero sqc2 f+0x40
     pos, f+0x50 conj-quat, f+0x60 pre-quat; f+0x30/0x70/0x74/0x78 = 0) */
DropGateAction::DropGateAction() { }
/* 00221410 (96B) dtor (vtable; FUN_00105c10 base) */
long DropGateAction::~DropGateAction(short free) { }
/* 00221470 (120B) Apply (f+0x30 = p4 (gate-id); copy p5 quat pair into f+0x40-4c;
     VU0 normalize p6 quat into f+0x50 via _vrsqrt + mulq; f+0x74 = p1 / 2.0
     (drop-x); f+0x70 = p2 / 2.0 (drop-y); VU0 quat-mul auRam004a7700 * f+0x50
     conj (_vopmula/_vopmsub) -> f+0x60; FUN_00106230 base-call) */
void DropGateAction::Apply(float dx, float dy, int self, u32 p4, u64 *p5, u8 (*p6)[16]) { }

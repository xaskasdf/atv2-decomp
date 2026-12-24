/* TripleZoneLightController - 5 funcs (3-zone light take-over controller)
 * helpers: FUN_00105b30/00105c10/00106230 (PhysicsResponse base), FUN_00103e70
 *     free
 * fields: obj+0x34 zones-arr, +0x2c (inside zones)+0x44 take-over table,
 *     obj+0x38 count, +0x3c/0x40/0x44 active-zone ids
 * vtable: 0x457cb0
 */

/* 00221670 (76B) ctor (FUN_00105b30 base; vtable 0x457cb0; f+0x34/0x38/0x3c = 0;
     f+0x40 = -1; f+0x44 = 0) */
TripleZoneLightController::TripleZoneLightController() { }
/* 002216c0 (96B) dtor (vtable; FUN_00105c10 base) */
long TripleZoneLightController::~TripleZoneLightController(short free) { }
/* 00221720 (12B) SetZones (f+0x34 = p2; f+0x30 = p3; FUN-00106230 base-call) */
void TripleZoneLightController::SetZones(int self, u32 zones, u32 count) { }
/* 002217f0 (68B) Activate (only if f+0x40 == -1 (no-take); f+0x40 = p2; f+0x3c
     = p2; f+0x44 = p3; f+0x38 = 0; vptr+0x20 base-call) */
void TripleZoneLightController::Activate(int self, u32 zone, u32 p3) { }
/* 00221840 (228B) AdvanceZone (walk zones-arr f+0x2c entries, stride 0xc over
     f+0x44 table; if fan-id == arg-2: fetch light-var child (via zone-arr f+0x34
     -> +0x34 arr and piVar2[1..2]) (child->+0x1dc = 1; child vptr+0x88 / +0x80 /
     +0x20 base-calls (turn-fans-on,parent,takeover))) */
void TripleZoneLightController::AdvanceZone(int self, int entry) { }

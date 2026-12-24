/* CollisionSounds - 8 funcs (collision-sound-bank container)
 * mem-tags: 0x4291c8/0xff9/0x1005/0x101e/0x1034, 0x42a1c0-0x42a240 keys,
 *     0x429368/0x4291f0/0x4296e0 defaults, 0x4296a0/0x4296c0
 * fields: f+0x30 count-a, +0x34 arr-a (stride 0x1a0: +0x178 vptr, +0x180-0x19c
 *     vecs, +0x120/0x124 ids), +0x38 count-b, +0x3c arr-b
 * vtables: 0x4569d0 (container), 0x4569c0/0x4569b0 (sub-objs)
 * helpers: FUN-00105b30/00105c10 (PhysicsResponse), FUN-00103f20/00103df0/00103ee0
 *     /00103e30 (alloc/free), FUN-0034d200 (vtable-pool 0x2046d0), FUN-00141810/
 *     001421b0/001039d0 (parse), FUN-0036fa00/0036fb98/00370160 (strings)
 */

/* 00205d90 (60B) ReleaseA (if f+0x34: FUN-00103f20 (arr-0x10); = 0) */
void CollisionSounds_ReleaseA_00205d90(int self) { }
/* 00205dd0 (68B) ctor (FUN-00105b30 base; vtable 0x4569d0 at obj+8; f+0x30-0x3c
     = 0) */
CollisionSounds::CollisionSounds() { }
/* 00205e20 (156B) dtor (vtable; release f+0x34 + f+0x3c; FUN-00105c10 base) */
long CollisionSounds::~CollisionSounds(short free) { }
/* 00206340 (92B) ReleaseBoth (release f+0x34 + f+0x3c) */
void CollisionSounds_ReleaseBoth_00206340(int self) { }
/* 002063a0 (60B) SubSet-ctor (vtable 0x4569c0 at obj+0x104; name = 0x4291f0) */
u64 CollisionSounds_SubSet_002063a0(u64 self) { }
/* 00206420 (200B) Obj-ctor (vtable 0x4569b0 at obj+0x14c; VU0-zero f+0x110/0x120
     /0x130; name = 0x4296e0 clip 0x103; copy uRam-004a73f0-0x41c vecs; f+0x140 =
     1, f+0x148 = 1) */
u64 CollisionSounds_Obj_00206420(u64 self) { }
/* 00205ec0 (504B) Scene_internal_00205ec0 Load (counts (+0x30/0x38); alloc arrs
     (0x1a0-rows, 0xff9/0x1005) + FUN-0034d200 (0x2046d0); per-row: FUN-1039d0 +
     FUN-00141810 + row vptr+0x178->+8 (load)) */
u32 Scene_internal_00205ec0(int self, u64 parent) { }
/* 002060c0 (632B) Scene_internal_002060c0 Register (cfg-gate; walk rows: alloc
     0x2c desc (0x101e/0x1034): id/vecs/+0x124/+0x120 ids; mgr vptr+0xa8 (row, desc,
     1-or-0): fail -> FUN-1039d0 (0x42a240 backup)) */
u32 Scene_internal_002060c0(int self, u64 p2, u64 p3) { }

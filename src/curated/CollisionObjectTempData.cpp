/* CollisionObjectTempData - 17 funcs (collision-sound-set temp objs + scene-load)
 * globals: uRam004a73f0-0x41c (default vecs), 0x4296e0/0x4291f0 (default-names),
 *     0x42a280 (name-clamp 0x32), 0x42a390/0x42a398/0x42a3a0
 * mem-tags: 0x4291c8/0x1106/0x1117/0x1144, 0x429478-0x42a390 (keys)
 * fields: f+0x110-0x13c (3 vecs), +0x140/0x144 flags, +0x148 mode, +0x150 name,
 *     +0x254-0x278 floats, +0x280 quat, (holder): f+8 model-obj, +0xc set-obj
 * vtables: 0x4569b0 (base), 0x4569a0 (named), 0x456990 (phys), 0x456980 (lite),
 *     0x456960/0x456940 (pair-objs), 0x456930
 * helpers: FUN-00206420 (CollisionSounds_Obj base), FUN-00142150/001421b0/00142
 *     200/00142250 (per-item-parse), FUN-0036fa00/0036fb98/0036fb18/00370160/0036
 *     f8b8 (strings), FUN-00103e30/00103e70/00103f20 (alloc/free), FUN-001039d0,
 *     FUN-001b10d0 (model), FUN-001657c0/00164dd0 (pos/dir), soultree_internal_
 *     00168080, FUN-00105fa0, FUN-0036fd20 (pool-hook)
 */

/* 002064f0 (288B) SetLoad (FUN-00142150 (0x429478, 0x4296e0 name, clamp 0x42a280);
     FUN-00142250 (0x429598 -> f+0x110, 0x429bf8 -> f+0x120, 0x42a288 -> f+0x130
     vecs via 0x4a73f0/0x4a7420/0x4a7410 defaults); FUN-001421b0 (0x42a298 -> f+
     0x140, 0x42a2b0 -> f+0x144); return 1) */
u32 CollisionObjectTempData_SetLoad_002064f0(u64 self, u64 p2) { }
/* 00206610 (120B) Named-ctor (FUN-00206420 base; vtable 0x4569a0 at obj+0x14c;
     f+0x150 = 0x4296e0-default (clip 0x103)) */
u64 CollisionObjectTempData_Named_00206610(u64 self) { }
/* 00206690 (32B) SetLoad-entry (FUN-002064f0; return 1) */
u32 CollisionObjectTempData_SetLoadEntry_00206690(u64 p1) { }
/* 002066b0 (144B) Phys-ctor (FUN-00206420 base; vtable 0x456990 at obj+0x14c;
     VU0-zero sqc2 f+0x280 quat (0x3f800000 w); f+0x150 = 0x4291f0-name; f+0x254-
     0x278 = 0) */
u64 CollisionObjectTempData_Phys_002066b0(u64 self) { }
/* 00206740 (76B) Phys-dtor (vtable 0x456990 at obj+0x14c; free-arg) */
long CollisionObjectTempData_PhysDtor_00206740(long self, short free) { }
/* 00206790 (360B) PhysLoad (FUN-00142150 (0x429478 name -> f+0x150); FUN-00142200
     floats (0x42a2c8-0x42a380 -> f+0x254-0x278 with 1.0/0.5 defaults) + FUN-00142
     250 (0x42a2e0 quat -> f+0x280); return 1) */
u32 CollisionObjectTempData_PhysLoad_00206790(int self, u64 p2) { }
/* 00206900 (64B) Lite-ctor (FUN-00206420 base; vtable 0x456980 at obj+0x14c;
     f+0x150/0x154/0x158 = 0) */
u64 CollisionObjectTempData_Lite_00206900(u64 self) { }
/* 00206940 (192B) NameLoad (FUN-002064f0 base; FUN-00142150 (0x42a390 name or
     0x429478 fallback); clamp 0x42a280; copy); return 1) */
u32 CollisionObjectTempData_NameLoad_00206940(u64 self, u64 p2) { }
/* 00206a00 (24B) Pair-ctor (vtable 0x456960 at obj+4; obj+0 = 0) */
u64 CollisionObjectTempData_Pair_00206a00(u64 self) { }
/* 00206a20 (76B) Pair-dtor (vtable 0x456960; free-arg) */
long CollisionObjectTempData_PairDtor_00206a20(long self, short free) { }
/* 00206a70 (60B) Pair2-ctor (Pair-base; vtable 0x456940 at obj+4; obj+8/0xc = 0) */
u64 CollisionObjectTempData_Pair2_00206a70(u64 self) { }
/* 00206ab0 (124B) Pair2-dtor (vtable 0x456940; release obj+0xc (FUN-00103e70);
     Pair-base; free-arg) */
long CollisionObjectTempData_Pair2Dtor_00206ab0(long self, short free) { }
/* 00206d90 (32B) C-ctor (vtable 0x456930 at obj+0xc; obj+0/4/8 = 0) */
u64 CollisionObjectTempData_C_00206d90(u64 self) { }
/* 00206db0 (112B) C-dtor (vtable 0x456930; release obj+8 (FUN-00103e70); free-arg) */
long CollisionObjectTempData_CDtor_00206db0(long self, short free) { }
/* 00206b30 (104B) Scene_internal_00206b30 LoadNamed (alloc 0x260 (0x4291c8/0x1106)
     + FUN-00206610 -> holder+0xc; vptr+0x14c-obj vptr+8 (load, stream)) */
void Scene_internal_00206b30(int self, u64 p2) { }
/* 00206ba0 (496B) Scene_internal_00206ba0 Spawn (if holder+0xc name != default
     (FUN-0036f8b8): FUN-1039d0 (0x104, 0x42a398, +0x150-args); alloc 0x1d0 (0x1117)
     + FUN-001b10d0 (model) -> holder+8; model vptr+0x168->+0xa4 (load (+0x150,
     0, +0x144)): fail -> +8 = 0 + return set-obj; flags (+0x148 bit0 << 3) into
     model+0x173; name-clip 0x3f -> model+0x38; FUN-001657c0 (pos +0x110) + FUN_
     00164dd0 (dir +0x120/+0x130); soultree_internal_00168080 (tex by event-ctx
     +0x4c8/+0x354); FUN-00105fa0 (add-to-scene); free set-obj; pool-hook (FUN_
     0036fd20 (+0x38, 0x42a3a0, 7)): miss -> event-ctx +0x4c0 = model; return 1) */
u32 Scene_internal_00206ba0(int self, int p2) { }
/* 00206e20 (104B) Scene_internal_00206e20 LoadLite (alloc 0x160 (0x4291c8/0x1144)
     + FUN-00206900 -> holder+8; vptr+0x14c-obj vptr+0xc (load, stream)) */
void Scene_internal_00206e20(int self, u64 p2) { }

/* PhysicsObjectStaticModel - 2 funcs (physics-obj: static-model list holder)
 * helpers: FUN_00105b30/00105c10 (PhysicsResponse base), FUN_00103f20
 *     (delete-children), FUN_00103e70 free
 * vtable: 0x456890
 */

/* 00207420 (60B) ctor (FUN_00105b30 base; vtable 0x456890; f+0x30 count = 0;
     f+0x34 arr = 0) */
PhysicsObjectStaticModel::PhysicsObjectStaticModel() { }
/* 00207460 (240B) dtor (vtable; walk arr, child vptr+8 (child, 1) release-clear;
     FUN-00103f20 release-array; FUN-00105c10 base) */
long PhysicsObjectStaticModel::~PhysicsObjectStaticModel(short free) { }

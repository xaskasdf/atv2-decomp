/* AmbientSound - 3 funcs (one-ambient-sound PhysicsResponse + scene-load inter)
 * mem-tags: 0x429368, 0x42a0b0/0x42a0c8/0x42a180, 0x4291c8/0xef3
 * signatures-arr stride 0xc; SoundInterface_objects (0x205160)
 * helpers: FUN_00105b30/00105c10 (PhysicsResponse base), FUN_00103f20
 *     (release-list), FUN_00103e70 free; FUN-00103ee0 (alloc-with-tag),
 *     FUN-0034d200 (table-init), FUN-00141810/001421b0 (per-scene-load),
 *     FUN-001039d0 (obj-init)
 * vtable: 0x456bd0
 */

/* 00205310 (60B) ctor (FUN_00105b30 base; vtable 0x456bd0 at obj+8;
     f+0x30 count=0; f+0x34 arr=0) */
AmbientSound::AmbientSound() { }
/* 00205350 (128B) dtor (vtable; release arr (arr-0x10 base) via FUN-00103f20;
     FUN-00105c10 base; free-arg) */
long AmbientSound::~AmbientSound(short free) { }
/* 002053d0 (280B) Scene-load helper (fun-00141810 (0x429368); fun-001421b0
     (0x42a0b0, 0, f+0x30 count); alloc count* 0xc+0x10 (tag 0x4291c8/0xef3);
     table-init (0x205160, 0, 0xc) -> f+0x34 arr; walk: FUN-1039d0 (0x104,
     0x42a0c8, i+1) child-init; child vptr+8 (child, parent); stride 0xc) */
u32 Scene_internal_002053d0(int self, u64 parent) { }

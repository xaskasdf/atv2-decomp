/* AmbientSounds - 3 funcs (ambient-sound-list container over PhysicsResponse obj)
 * helpers: FUN_00105b30/00105c10/00105fa0 (PhysicsResponse base), FUN_00103f20
 *     (array-release), FUN_00103e70 free; Scene_internal_00205230 (spawn-child)
 * vtable: 0x456b50
 */

/* 002054f0 (144B) Tick (walk count f+0x30, stride 0xc over arr f+0x34;
     Scene_internal_00205230 (spawn-child at entry); FUN-00105fa0 (tick-child,
     flag 2)) */
u32 AmbientSounds::Tick(u64 self, u64 p2) { }
/* 00205580 (60B) ctor (FUN_00105b30 base; vtable 0x456b50; f+0x30 count = 0;
     f+0x34 arr = 0) */
AmbientSounds::AmbientSounds() { }
/* 002055c0 (128B) dtor (vtable; release arr via FUN-00103f20 (arr-0x10 base);
     FUN_00105c10 base) */
long AmbientSounds::AmbientSoundsDelThis(short free) { }

/* SoultreeSounds - 5 funcs (soultree-loop audio-anim bummer holder obj)
 * mem-tags: 0x42a140/0x42a160/0x42a180, 0x4291c8/0xfb5
 * signatures-arr stride 0x180 (per-tree entries with +0x148 sub-obj kinks)
 * helpers: FUN_00105b30/00105c10 (PhysicsResponse base), FUN_00103f20
 *     (release-list), FUN_00103e70 free; FUN-00103ee0 (alloc-with-tag),
 *     FUN-0034d200 (table-init 0x204460), FUN-00141810/001421b0 (per-scene-load)
 *     FUN-001039d0 (obj-init)
 * vtable: 0x456a50
 */

/* 00205a40 (128B) Tick (walk count f+0x30, stride 0xc over arr f+0x34;
     child-vptr+0xc (0, p2) start-anim-loop) */
u32 SoultreeSounds::Tick(int self, u64 p2) { }
/* 00205ae0 (60B) ctor (FUN_00105b30 base; vtable 0x456a50 at obj+8; f+0x30
     count=0; f+0x34 arr=0) */
SoultreeSounds::SoultreeSounds() { }
/* 00205b20 (128B) dtor (vtable; release arr (arr-0x10 base) via FUN-00103f20;
     FUN-00105c10 base; free-arg) */
long SoultreeSounds::~SoultreeSounds(short free) { }
/* 00205cc0 (196B) Load-or-StartSound (gated by *DAT_00404818 != 0; walk count
     f+0x30, stride 0x180; call obj+8 sub-tree vptr+0x9c (i+1, entry-base,
     entry+0x148) parse; if failed: FUN-001039d0 (0x100, 0x42a180, i+1) entry-
     init backup) */
u32 SoultreeSounds_Load::ParseLoad(int self, u64 p2, u64 p3) { }
/* 00205ba0 (280B) Scene-load helper (fun-00141810 (0x429368); fun-001421b0
     (0x42a140, 0, f+0x30 count); alloc count* 0x180+0x10 (tag 0x4291c8/0xfb5);
     table-init (0x204460, 0, 0x180) -> f+0x34 arr; walk: FUN-1039d0 (0x104,
     0x42a160, i+1); child vptr (f+0x178)-> +8 (child, parent); stride 0x180) */
u32 SoultreeSounds_Load_00205ba0::Load2(soultree *self, u64 parent) { }

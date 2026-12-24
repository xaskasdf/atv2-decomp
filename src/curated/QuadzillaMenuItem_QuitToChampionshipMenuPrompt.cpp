/* QuadzillaMenuItem_QuitToChampionshipMenuPrompt - 3 funcs (champ menu prompt)
 * vtables: 0x45db30; parent+0x34: obj+0x34 sub-obj (+0x20 flags, +0x34 id),
 *     obj+8 vptr+0x7c/0x78
 * helpers: FUN_002c5880/002c5980/002c5a40 (base), FUN_00103e70 free
 */

/* 002c6df0 (52B) ctor (FUN_002c5880 base; vtable 0x45db30 at item+0x2c) */
QuadzillaMenuItem_QuitToChampionshipMenuPrompt::QuadzillaMenuItem_QuitToChampionshipMenuPrompt() { }
/* 002c6e30 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_QuitToChampionshipMenuPrompt::~QuadzillaMenuItem_QuitToChampionshipMenuPrompt(short free) { }
/* 002c6e90 (180B) Advance/Select (only event-4; only if parent+0x34 sub-obj;
     parent vptr+0x7c; sub-obj+0x20 |= 0x1c; sub-obj vptr+0x78
     (sub-obj, sub-obj+0x34, -1); FUN_002c5a40) */
u32 QuadzillaMenuItem_QuitToChampionshipMenuPrompt::Advance(u64 self, long mode, u64 p3) { }

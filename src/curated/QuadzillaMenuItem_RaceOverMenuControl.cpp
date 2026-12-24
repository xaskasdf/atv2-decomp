/* QuadzillaMenuItem_RaceOverMenuControl - 3 funcs (race-over screen control item)
 * vtables: 0x45da30; parent+0x34: obj+8 vptr+0x7c, obj+0x38 dialog vptr+0x78
 * helpers: FUN_002c5880/002c5980/002c5a40 (base), FUN_00103e70 free
 */

/* 002c8060 (52B) ctor (FUN_002c5880 base; vtable 0x45da30 at item+0x2c) */
QuadzillaMenuItem_RaceOverMenuControl::QuadzillaMenuItem_RaceOverMenuControl() { }
/* 002c80a0 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_RaceOverMenuControl::~QuadzillaMenuItem_RaceOverMenuControl(short free) { }
/* 002c8100 (156B) Advance/Select (only event-4; only if parent+0x38 dialog;
     parent vptr+0x7c; dialog vptr+0x78 (dialog, parent, parent+0x88);
     FUN_002c5a40 base) */
u32 QuadzillaMenuItem_RaceOverMenuControl::Advance(u64 self, long mode, u64 p3) { }

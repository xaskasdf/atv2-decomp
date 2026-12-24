/* QuadzillaMenuItem_PositionOverlaySelector - 4 funcs (position-overlay select)
 * globals: DAT_00404818 (cfg: +0x29c manager-obj; +0xc0 -> obj+0xe0
 *     (overlay-screen))
 * vtables: 0x45da90 (position-overlay-selector), 0x45da70 (overlay-menu generic);
 *     parent+0x34: obj+0x104 set-flag, obj+0x88 id, overlay vptr+0x78
 * helpers: FUN_002c5880/002c5980/002c5a40 (base), FUN_00103e70 free
 */

/* 002c7b60 (52B) ctor (FUN_002c5880 base; vtable 0x45da90 at item+0x2c) */
QuadzillaMenuItem_PositionOverlaySelector::QuadzillaMenuItem_PositionOverlaySelector() { }
/* 002c7ba0 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_PositionOverlaySelector::~QuadzillaMenuItem_PositionOverlaySelector(short free) { }
/* 002c7c00 (144B) Advance/Select (only event-4; parent+0x104 = 1; overlay
     (manager+0xc0->obj+0xe0) vptr+0x78 (overlay, parent, parent+0x88);
     FUN_002c5a40) */
u32 QuadzillaMenuItem_PositionOverlaySelector::Advance(u64 self, long mode, u64 p3) { }
/* 002c7c90 (52B) alt-ctor (same, vtable 0x45da70) */
u64 QuadzillaMenuItem_PositionOverlaySelector_002c7c90::CtorAlt(u64 self) { }

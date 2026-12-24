/* QuadzillaGhostMenu - 3 funcs (ghost-replay menu item)
 * globals: DAT_00404818 (cfg: +0x29c manager-obj; manager+0xc0 + FUN-002ef600)
 * vtables: 0x45dc50; parent+0x34: obj+0x34 sub-obj, obj+8 vptr+0x84/0x7c;
 *     manager+8: vptr+0x1a0
 * helpers: FUN_002ef600 (skip-dialog), FUN_002c5880/002c5980/002c5a40 (base),
 *     FUN_00103e70 free
 */

/* 002c5e50 (56B) ctor (FUN_002c5880 base; vtable 0x45dc50 at item+0x2c;
     item+0x48 = 0) */
QuadzillaGhostMenu::QuadzillaGhostMenu() { }
/* 002c5e90 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaGhostMenu::~QuadzillaGhostMenu(short free) { }
/* 002c5ef0 (236B) Advance/Select (only event-4; parent obj+0x34 sub-obj;
     if sub-obj (f+0x104-clear + parent-sub vptr+0x84); else item+0x48 != 0:
     FUN-002ef600 skip; manager vptr+0x1a0 (0, p3+8, 0, 0); parent vptr+0x7c;
     FUN_002c5a40 base) */
u32 QuadzillaGhostMenu::Advance(u64 self, long mode, u64 p3) { }

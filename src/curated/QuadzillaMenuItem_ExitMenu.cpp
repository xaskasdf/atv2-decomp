/* QuadzillaMenuItem_ExitMenu - 4 funcs (exit/close-menu item)
 * vtables: 0x45dc30 (exit-menu), 0x45dc10 (exit-menu-alt);
 * helpers: FUN_002b93b0 (close-screen-with-parent), FUN_002c5880/002c5980
 *     /002c5a40 (base), FUN_00103e70 free
 */

/* 002c5fe0 (52B) ctor (FUN_002c5880 base; vtable 0x45dc30 at item+0x2c) */
QuadzillaMenuItem_ExitMenu::QuadzillaMenuItem_ExitMenu() { }
/* 002c6020 (96B) dtor (vtable 0x45dc30; FUN_002c5980 base) */
long QuadzillaMenuItem_ExitMenu::~QuadzillaMenuItem_ExitMenu(short free) { }
/* 002c6080 (104B) Advance/Select (only event-4; FUN_002b93b0 (p3, item+0x34
     parent-backref); FUN_002c5a40) */
u32 QuadzillaMenuItem_ExitMenu::Advance(u64 self, long mode, u64 p3) { }
/* 002c60f0 (52B) ctor-alt (vtable 0x45dc10, same shape) */
u64 QuadzillaMenuItem_ExitMenu_CtorAlt_002c60f0(u64 self) { }

/* QuadzillaUIPageSettings_Game - 5 funcs (game-settings UI page)
 * globals: DAT_00404818 (cfg: +4 (settings-tabs: +0x10 arr, obj+0x18 vptr+0x48
 *     availability-check))
 * helpers: FUN_00234130/00233ca0/0025be60/0025c090/0025c510/0025c750 (QuadzillaUI
 *     Page base), QuadzillaUIPages_internal_0025c1a0, FUN_0025d700, FUN_00151e10
 *     FUN_00103e70 free
 * vtable: 0x45c210 (alt maybe 0x45c2xx, slot +  alternate)
 */

/* 00286330 (52B) ctor (FUN_0025be60 base; vtable 0x45c210 at obj+8) */
QuadzillaUIPageSettings_Game::QuadzillaUIPageSettings_Game() { }
/* 00286370 (96B) dtor (vtable; FUN_0025c090 base) */
long QuadzillaUIPageSettings_Game::~QuadzillaUIPageSettings_Game(short free) { }
/* 002863d0 (72B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN_0025d700
     (0x434640); FUN_00151e10 (obj+0x414, 3)) */
u64 QuadzillaUIPageSettings_Game::OnSwitch(u64 self) { }
/* 00286420 (228B) OnMenu (FUN_00234130 base (1); if page+0x428 = 0, page+0x550 =
     0: key-0x29 arg-0 => vptr+0xc8 (1); obj+0x3e0 = 1; key-0x2a arg-0 ->
     sub-obj+0x1a0f = (char)arg-0; vptr+0xc4 (0x11,1,1); obj+0x3e0 = 1;
     FUN_0025c510 base) */
void QuadzillaUIPageSettings_Game::OnMenu(u64 self, long p2, long p3) { }
/* 00286510 (176B) OnDraw-widgets (loop 4 settings tabs via cfg+4 arr; if
     (vptr+0x48 availability-func) == 0: FUN_00233ca0 (p2, idx+1, 2) bar-dim
     else bar-mode 1; FUN_0025c750 base) */
void QuadzillaUIPageSettings_Game::OnDraw(u64 self, u64 p2) { }

/* QuadzillaMenuItem_QuitToMenu - 3 funcs (in-event quit-to-menu prompt item)
 * globals: DAT_00404818 (cfg: +0x298 event-screen, +0x29c manager-obj; 
 *     manager+0x17c = next-screen-id; event-screen+0x36d dirty)
 * vtables: 0x45db70 (quit-to-menu); children+0x34: obj+8 vptr+0x7c/0x78;
 *     obj+0x38 = dialog-screen; manager+8: vptr+0x128
 * helpers: FUN_00322be0/00322c20/00322f70 (SFX), FUN_002be370/002be3c0
 *     (dialog-show/hide), FUN_002bca60 (dialog-release), FUN_002c5880/002c5980
 *     /002c5a40 (base), FUN_00103e70 free
 */

/* 002c69e0 (56B) ctor (FUN_002c5880 base; vtable 0x45db70 at item+0x2c;
     item+0x48 = 0) */
QuadzillaMenuItem_QuitToMenu::QuadzillaMenuItem_QuitToMenu() { }
/* 002c6a20 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_QuitToMenu::~QuadzillaMenuItem_QuitToMenu(short free) { }
/* 002c6a80 (500B) Advance/Select (only event-4; only if parent+0x38 dialog valid;
     SFX pre-check (FUN-00322be0 vs FUN-00322c20); parent vptr+0x7c;
     first-press (item+0x48==0): show dialog (FUN-002be370, 1); auto-hide if
     0x36d; play SFX (FUN-00322f70) if timers match; else manager+0x17c = 0x36;
     FUN-002bca60 release; clear dialog if same; play SFX unless state 2/3;
     then re-forward: vptr+0x128 (mgr, 0) if gone; dialog vptr+0x78 forward;
     FUN_002c5a40 base) */
u32 QuadzillaMenuItem_QuitToMenu::Advance(u64 self, long mode, u64 p3) { }

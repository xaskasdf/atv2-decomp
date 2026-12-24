/* QuadzillaMenuItem_QuitToMainMenuPrompt - 3 funcs (quit-to-main-menu prompt)
 * globals: DAT_00404818 (cfg: +0x298 event-screen +0x36d dirty)
 * vtables: 0x45db50; parent+0x34: obj+8 vptr+0x7c, obj+0x38 dialog vptr+0x78
 * helpers: FUN_002be370/002be3c0 (dialog-show/hide), FUN_002c5880/002c5980
 *     /002c5a40 (base), FUN_00103e70 free
 */

/* 002c6c80 (52B) ctor (FUN_002c5880 base; vtable 0x45db50 at item+0x2c) */
QuadzillaMenuItem_QuitToMainMenuPrompt::QuadzillaMenuItem_QuitToMainMenuPrompt() { }
/* 002c6cc0 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_QuitToMainMenuPrompt::~QuadzillaMenuItem_QuitToMainMenuPrompt(short free) { }
/* 002c6d20 (208B) Advance/Select (only event-4; only if parent+0x38 dialog valid;
     parent vptr+0x7c; show dialog (FUN-002be370, 5); auto-hide if 0x36d;
     dialog vptr+0x78 (dialog, parent, parent+0x88); FUN_002c5a40 base) */
u32 QuadzillaMenuItem_QuitToMainMenuPrompt::Advance(u64 self, long mode, u64 p3) { }

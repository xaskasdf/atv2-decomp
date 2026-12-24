/* QuadzillaMenuItem_ContinueChampionshipEvent - 3 funcs (event-menu continue item)
 * globals: DAT_00404818 (cfg: +0x298 event-screen, +0x29c manager-obj;
 *     manager+0x17c = next-screen-id)
 * vtables: 0x45dbb0; manager+8: vptr+0x1a0 (switch-screen), +0x128 (advance);
 *     parent+0x34 obj+8: vptr+0x7c
 * helpers: FUN_002c5880/002c5980/002c5a40 (base), FUN_00103e70 free
 */

/* 002c66b0 (52B) ctor (FUN_002c5880 base; vtable 0x45dbb0 at item+0x2c) */
QuadzillaMenuItem_ContinueChampionshipEvent::QuadzillaMenuItem_ContinueChampionshipEvent() { }
/* 002c66f0 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_ContinueChampionshipEvent::~QuadzillaMenuItem_ContinueChampionshipEvent(short free) { }
/* 002c6750 (244B) Advance/Select (only event-4; manager vptr+0x1a0
     (mgr, 0, p3+8, 0, 0) switch; parent vptr+0x7c; if event-screen 0x36d clean:
     manager vptr+0x128 (0); else manager+0x17c = 7 then vptr+0x128;
     FUN_002c5a40 base) */
u32 QuadzillaMenuItem_ContinueChampionshipEvent::Advance(u64 self, long mode, u64 p3) { }

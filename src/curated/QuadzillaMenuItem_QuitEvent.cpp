/* QuadzillaMenuItem_QuitEvent - 3 funcs (event-menu quit/confirm item)
 * globals: DAT_00404818 (cfg: +0x298 event-screen, +0x29c manager-obj;
 *     manager+0x17c/0x180 = screen-ids, event-screen+0x584/0x60c/0x188c stat
 *     tracking, +0x36d/0x36e dirty-checks)
 * vtables: 0x45dbd0; manager+8: vptr+0x118 (dialog-close), +0x1a0 (switch),
 *     +0x128 (advance); parent+0x34 obj+8: vptr+0x7c
 * helpers: FUN_00322440 (play-SFX), FUN_00322be0 (SFX-len?), FUN_0036fa00
 *     (sound-queue), FUN_002ef600 (skip-dialog), FUN_002c5880/002c5980/002c5a40
 *     (base), FUN_00103e70 free
 */

/* 002c6430 (52B) ctor (FUN_002c5880 base; vtable 0x45dbd0 at item+0x2c) */
QuadzillaMenuItem_QuitEvent::QuadzillaMenuItem_QuitEvent() { }
/* 002c6470 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_QuitEvent::~QuadzillaMenuItem_QuitEvent(short free) { }
/* 002c64d0 (476B) Advance/Select (only event-4; play-SFX via FUN_00322440;
     if no-dirty 0x36e or SFX ok: manager vptr+0x118 (dialog-close);
     FUN_002ef600 (skip); vptr+0x1a0 switch; parent vptr+0x7c; else path-2:
     vptr+0x1a0 switch; parent vptr+0x7c; SFX-len (FUN-00322be0) -> FUN-0036fa00
     event-screen +0x584 = queue + 0x60c + (len  percent) * 0x100;
     event-screen +0x188c counter++; manager+0x180 = 5; manager vptr+0x128) */
u32 QuadzillaMenuItem_QuitEvent::Advance(u64 self, long mode, u64 p3) { }

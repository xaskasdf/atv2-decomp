/* QuadzillaUIPageProfileStore_Goggle - 4 funcs (gear-store page: Goggle, slot 2)
 * globals: DAT_00404818 (cfg: +0x2d0 gear-store-obj (FUN-002f7760/002f75c0/
 *     002f7630 walkthrough, FUN-002f76a0 restore), +0x55c profile (event-screen
 *     0x544 +0x5b0 lock-table), page +0x1a12 state-byte, +0x6a4/0x6a8 sfx);
 *     page: +0x264 player-obj, +0x24c widget-set, +0x550 idle, +0x574 slot-restore,
 *     +0x590-0x59c rows arr, +0x594/0x598 scroll-limits, +0x3e0 dirty
 * helpers: FUN_0029d2f0/0029d360 (QuadzillaUIPageProfileStoreGear base), FUN-
 *     00293bb0 (goto-screen), FUN-00234x-prime/002344e0 (widget-fetch), FUN-
 *     002314b0/002313e0 (widget-anim), FUN-002aec30 (rows-op), FUN-00103ee0
 *     (0x430c60/0x582e), FUN-00103e70 free
 * vtable: 0x45a3c0 (page-id 0x434ee0)
 */

/* 002a0060 (68B) ctor (FUN_0029d2f0 base; vtable 0x45a3c0 at obj+8; FUN_0025d700 (0x434ee0)) */
QuadzillaUIPageProfileStore_Goggle::QuadzillaUIPageProfileStore_Goggle() { }
/* 002a00b0 (128B) dtor (vtable; FUN-002f76a0 (cfg+0x2d0, 0, 2, obj+0x574);
     FUN-0029d360 base; free-arg) */
long QuadzillaUIPageProfileStore_Goggle::~QuadzillaUIPageProfileStore_Goggle(short free) { }
/* (1184B) OnOpen shared base QuadzillaUIPages_internal_0029f880 — see Helmet.cpp */
/* 002a05d0 (820B) OnMenu (p2==0 idle; player-id = **0x264; key-0x23/0x24: FUN-00293bb0
     (0x31/0x33, 0); key-0x25: scroll-down (FUN-002f7630 loop; FUN-0029dd20 (4);
     +0x5b0-lock check -> vptr+0x90 sfx (page+0x6a4/0x6a8)); key-0x26: scroll-up
     else (FUN-002f75c0 walk); key-0x2a: (if player-id != 2) FUN-0029daa0 +
     FUN-0029dd20 (4); thunk_FUN_00293ae0 base) */
QuadzillaUIPageProfileStore_Goggle::OnMenu(u64 self, long p2, u64 p3) { }

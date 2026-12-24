/* QuadzillaMenuItem_OverlayMenu - 2 funcs (overlay/toggle HUD item)
 * globals: DAT_00404818 (cfg: +0x298 event-screen (+0x544 sound-id and
 *     +0x650 mode toggles AND +0x6a0 sync-flag on snd))
 * vtables: 0x45da70 (regen-4); children: parent+0x34-> +0x110 sub-obj
 *     with vptr+8 -> return-id
 * helpers: FUN_002c5980/002c5a40 (base), FUN_00103e70 free
 */

/* 002c7cd0 (96B) dtor (vtable 0x45da70; FUN_002c5980 base) */
long QuadzillaMenuItem_OverlayMenu::~QuadzillaMenuItem_OverlayMenu(short free) { }
/* 002c7d30 (168B) Activate (arg-0 or 1; parent+0x34 sub-obj (+0x110)); if return-
     id in 0..4: toggle event-screen + (id + 0x650) state-byte; if sound-set
     +0x544 and id==0: sync +0x6a0 <- +0x650 toggled state; FUN_002c5a40 base) */
u32 QuadzillaMenuItem_OverlayMenu::Activate(int self, long p2) { }

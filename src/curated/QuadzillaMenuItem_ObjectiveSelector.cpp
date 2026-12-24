/* QuadzillaMenuItem_ObjectiveSelector - 3 funcs (objective-icon visibility list)
 * globals: DAT_00404818 (cfg: +0x298 event-screen (+0x544 sound-obj, +
 *     0x6a8/0x6a4 state-slot), +0x2dc/0x2d8 (fan-obj-ids))
 * helpers: ContainerList_init_002c9360/002c9390/002c9410/002c9560 (Container-
 *     lists), FUN_001514d0 (overlay-hide/state), FUN-002c5880/002c5980/002c5a40
 *     (base), FUN-00103e70/00103f20 free
 * vtable: 0x45daf0
 */

/* 002c71d0 (112B) ctor (FUN-002c5880 base; vtable 0x45daf0 at item+0x2c;
     item +0x48 ContainerList obj init (FUN-002c9360) + slot-add 1 mode (0x10);
     FUN-002c9410 (item-list, arg-3) fetch-str; return) */
int QuadzillaMenuItem_ObjectiveSelector::ctor(int self, u64 p2, u64 p3) { }
/* 002c7240 (116B) dtor (vtable 0x45daf0; release item+0x50-stride via FUN-
     00103f20; FUN-002c5980 base; free-arg) */
long QuadzillaMenuItem_ObjectiveSelector::~(short free) { }
/* 002c72c0 (396B) Advance/Select (arg-2 == 0 or 1; walk item-arr (FUN-002c9560
     i): FUN-001514d0 (state, -5-or-5); if sound-obj (cfg+0x298+0x544 present):
     sync-event-screen +0x6a8/+0x6a4 (fetch-fan-id (cfg+0x2dc/0x2d8 +0x34));
     FUN-002c5a40 base) */
u32 QuadzillaMenuItem_ObjectiveSelector::Advance(u64 self, long mode, u64 p3) { }

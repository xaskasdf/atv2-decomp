/* QuadzillaMenuItem_CameraLockSelector - 3 funcs (in-event cam-lock toggle)
 * globals: DAT_00404818 (cfg: +0x29c manager-obj (+0xc0 -> obj+0x110 chase-cam,
 *     +0x17c screen-id), event-screen (+0x7d8 flag, +0x79c secondary-check))
 * vtables: 0x45da50; parent+0x34: obj+8 vptr+0x94/0x7c, obj+0x108 lock-flag,
 *     obj+0x38 dialog, obj+0x88 id; manager+8: vptr+0x1a0/0x128
 * helpers: FUN_001c2bd0 (chase-cam-snap), FUN_002c5880/002c5980/002c5a40 (base),
 *     FUN_00103e70 free
 */

/* 002c7de0 (52B) ctor (FUN_002c5880 base; vtable 0x45da50 at item+0x2c) */
QuadzillaMenuItem_CameraLockSelector::QuadzillaMenuItem_CameraLockSelector() { }
/* 002c7e20 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_CameraLockSelector::~QuadzillaMenuItem_CameraLockSelector(short free) { }
/* 002c7e80 (476B) Advance/Select (key-0x20: parent vptr+0x94 (parent, lock-flag
     toggle); chase-cam FUN-001c2bd0 (2, 0, 0); key-4: dialog if parent+0x38;
     no-dialog: if event-screen +0x7d8 clean or +0x79c set: manager vptr+0x1a0
     switch + parent vptr+0x7c + manager vptr+0x128 (0); dialog: vptr+0x7c +
     dialog vptr+0x78 (dialog, parent, parent+0x88); FUN_002c5a40 base) */
u32 QuadzillaMenuItem_CameraLockSelector::Advance(u64 self, long mode, u64 p3) { }

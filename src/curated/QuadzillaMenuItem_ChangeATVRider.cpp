/* QuadzillaMenuItem_ChangeATVRider - 3 funcs (event-menu rider-change item)
 * globals: DAT_00404818 (cfg: +0x298 event-screen, +0x29c manager-obj)
 *     fields: [obj+0x36d/0x36e] dirty-checks, [obj+0x544/0x8/0x1890] sound-args
 * vtables: 0x45db90 (rider-change-item); via obj+0x34: vptr+0x7c; manager vptr+0x128
 * helpers: FUN_002c5880/002c5980/002c5a40 (QuadzillaMenuItem base), FUN_00322440
 *     (play-2d-sound), FUN_00103e70 free
 */

/* 002c6850 (64B) ctor (FUN_002c5880 base; vtable 0x45db90 at item+0x2c;
     item+0x48 = 6 event类型的-id; item+0x4c = 0) */
QuadzillaMenuItem_ChangeATVRider::QuadzillaMenuItem_ChangeATVRider() { }
/* 002c6890 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_ChangeATVRider::~QuadzillaMenuItem_ChangeATVRider(short free) { }
/* 002c68f0 (240B) Advance/Select (only event-4; if event-screen 0x36d 0x36e and
     item+0x4c != 0: FUN_00322440 (play-SFX); clear 0x36d; parent vptr+0x7c
     item->event-screen->0x17c = item+0x48 -> manager vptr+0x128 (0);
     FUN_002c5a40 base) */
u32 QuadzillaMenuItem_ChangeATVRider::Advance(u64 self, long mode, u64 p3) { }

/* QuadzillaMenuItem_MusicTrackChange - 3 funcs (event-menu music-track toggle)
 * globals: DAT_00404818 (cfg: +0x298 event-screen, +0x29c manager-obj)
 * vtables: 0x45dbf0; parent+0x34 obj+8: vptr+0x7c; manager+0xc0->obj+0xf8
 *     (music-screen) + vptr+0x78
 * helpers: FUN_002be370/002be3c0 (music-screen show/hide), FUN_002c5880/002c5980
 *     /002c5a40 (base), FUN_00103e70 free
 */

/* 002c6290 (52B) ctor (FUN_002c5880 base; vtable 0x45dbf0 at item+0x2c) */
QuadzillaMenuItem_MusicTrackChange::QuadzillaMenuItem_MusicTrackChange() { }
/* 002c62d0 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_MusicTrackChange::~QuadzillaMenuItem_MusicTrackChange(short free) { }
/* 002c6330 (252B) Advance/Select (only event-4; parent vptr+0x7c; music-screen
     f+0xf8: no-dirty 0x36d -> FUN_002be370(show,6) else (show,5); FUN_002be3c0
     (hide,0); music-screen vptr+0x78 (f+0xf8, parent, parent+0x88);
     FUN_002c5a40 base) */
u32 QuadzillaMenuItem_MusicTrackChange::Advance(u64 self, long mode, u64 p3) { }

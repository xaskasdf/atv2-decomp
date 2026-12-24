/* QuadzillaMenuItem_ReturnToParent - 3 funcs (return-to-parent/exit sub-menu)
 * globals: DAT_00404818 (cfg: +0x29c manager-obj (+0xc0 music-pool obj: +0xd8/
 *     0xdc/0xe0/0xf8/0x100/0x178/0x13c, +0x8 vptr+0x1a0), event-screen (+0x36d
 *     dirty, +0x7d8 in-event, +0x79c, +0x13c/0x140 state-bytes))
 * vtables: 0x45db10 (return-to-parent); music-pool + f+0xfe vptr+0x78
 * helpers: FUN-002be370/002be3c0 (music-window), FUN-002fd200 (wait-free),
 *     FUN-002c5880/002c5980/002c5a40 (base), FUN-00103e70 free
 */

/* 002c6f50 (60B) ctor (FUN-002c5880 base; vtable 0x45db10 at item+0x2c;
     item+0x48 = 0xffff (returned-id)) */
QuadzillaMenuItem_ReturnToParent::QuadzillaMenuItem_ReturnToParent() { }
/* 002c6f90 (96B) dtor (vtable; FUN-002c5980 base) */
long QuadzillaMenuItem_ReturnToParent::~QuadzillaMenuItem_ReturnToParent(short free) { }
/* 002c6ff0 (468B) Advance/Select (key-0x22: parent+0x140 mask = 1; music-window
     (mgr+0xc0-obj->+0xf8): if event-screen +0x36d clean: FUN-002be370 (show, 6)
     else +0x36d = 0 (window -> mgr+0x100 + 0x178); FUN-002be3c0 (window-hide, 0);
     window vptr+0x78 (mgr+0xdc, parent+0x88); parent vptr+0x7c; FUN-002c5a
     40; key-4: parent (event-screen +0x7d8 in-event? +0x79c backing? param==
     0-fallthrough): FUN-002fd200 (mgr, item+0x48 id); mgr+0x13c = 0; if arg-3 
     not-0: mgr vptr+0x1a0 (mgr, 0, p3+8, 0, 0) advance-toggle; parent +0x13c
     = 1; FUN-002c5a40; else-return-0) */
u32 QuadzillaMenuItem_ReturnToParent::Advance(u64 self, long mode, long p3) { }

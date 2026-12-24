/* QuadzillaMenuItem_RestartEvent - 2 funcs (pause-menu restart-event item)
 * globals: DAT_00404818 (cfg: +0x2e0 event-controller (+0x30 check);
 *     +0x34 obj -> +0xfc scale-set)
 * vtables: 0x45dc10 (delete-mode-era); item+0x2c child vptr+8
 * helpers: FUN_002f9600 (Restart event, param-0 first-tick / param-1 mid),
 *     FUN_002c5980/002c5a40 (base), FUN_00103e70 free
 */

/* 002c6130 (96B) dtor (vtable 0x45dc10; FUN_002c5980 base) */
long QuadzillaMenuItem_RestartEvent::~QuadzillaMenuItem_RestartEvent(short free) { }
/* 002c6190 (248B) Activate (arg-0 or arg-1; event-ctrl +0x30 check: FUN-002f9600
     (0/1, 1); child vptr+8 (0); event-ctrl +0xfc = 0x3fc00000 (1.5); FUN-002c5
     a40 base with param-2) */
u32 QuadzillaMenuItem_RestartEvent::Activate(u64 self, long p2, u64 p3) { }

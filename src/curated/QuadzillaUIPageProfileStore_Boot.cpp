/* QuadzillaUIPageProfileStore_Boot - 5 funcs (gear-store: boots, main hub)
 * globals: DAT_00404818 (cfg: +0x55c profile (0x1a10 state, 0x1a12 nav-byte),
 *     +0x298 event-screen (+0x544 event-ctx)); page: +0x234 sub-ctx (+0x17c/
 *     0x184 screen-ids), +0x264 player-obj, +0x248 widget, +0x550 idle, +0x3e0
 *     dirty
 * helpers: FUN-0025be60/0025c090/0025c510 /0025d430/0025c1a0/0025d700 (QuadzillaUIPage
 *     base), FUN-00234210/00234130 (widget-fetch), FUN-00189bf0 (set-label),
 *     Fun-00323a20/00323ac0 (event-ctx save-check), FUN-00151e10, FUN-00103e70
 *     free
 * vtable: 0x45a1c0 (page-id 0x434f40)
 */

/* 002a11c0 (60B) ctor (FUN_0025be60 base; vtable 0x45a1c0 at obj+8;
     obj+0x3e4 = 1) */
QuadzillaUIPageProfileStore_Boot::QuadzillaUIPageProfileStore_Boot() { }
/* 002a1200 (96B) dtor (vtable; FUN_0025c090 base) */
long QuadzillaUIPageProfileStore_Boot::~QuadzillaUIPageProfileStore_Boot(short free) { }
/* 002a1260 (84B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN_0025d700
     (0x434f40); FUN_00151e10 (0x414, 3); profile +0x1a12 = 2) */
u64 QuadzillaUIPageProfileStore_Boot::OnSwitch(u64 self) { }
/* 002a12c0 (80B) OnOpen (FUN-0025d430 refresh; widget-0xf (FUN-00234210 (0, 1,
     0xf)) vptr+0xc4-label (event-screen + 9)) */
void QuadzillaUIPageProfileStore_Boot::OnOpen(u64 self) { }
/* 002a1310 (548B) OnMenu (p2==0 idle; player-id = **0x264; key-0x26/0x25: page+
     0x3e0 = 1; key-0x29: FUN-00323a20 (event-ctx) + FUN-00323ac0: if -1.0-or-
     fail: vptr+0xc8 (1) else sub-ctx +0x184 = 7 + +0x17c = 0x36, profile+
     0x1a10 = 8; page+0x3e0 = 1; key-0x2a (if player-id != +0x248): by widget-idx
     5/4/3/2/1: profile+0x1a0d = 3 (mode-5) + vptr+0xc4 (0x15/0x25/0x2e/0x30/
     0x2f, 1, 1); else 0x3e0 = 0; FUN-0025c510 base) */
void QuadzillaUIPageProfileStore_Boot::OnMenu(u64 self, long p2, long p3) { }

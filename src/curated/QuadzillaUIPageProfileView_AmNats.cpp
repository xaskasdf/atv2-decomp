/* QuadzillaUIPageProfileView_AmNats - 4 funcs (profile-view page variant AmNats)
 * globals: DAT_00404818 (cfg: +0x2c8 profile-overlay)
 *     page fields: +0x234 sub-ctx (+0x30 state, +0x17d tab-char), +0x248/0x24c
 *     widget-set, +0x550 busy, +0x3e0 dirty
 * helpers: FUN_00295e80/00295ee0 (QuadzillaUIPageProfileView base), Quadzilla
 *     UIPages_internal_002960d0, FUN_002f58d0/002f59f0 (profile-page focus),
 *     FUN_00293bb0 (goto-screen), FUN_002344e0 (widget-fetch), FUN_00296e60
 *     (OnMenu base), FUN_0025d700 (set-page), FUN_00103e70 free
 * vtable: 0x45b2c0 (page-id 0x434d88)
 */

/* 00298550 (68B) ctor (FUN_00295e80 base; vtable 0x45b2c0 at obj+8; FUN_0025d700 (0x434d88)) */
QuadzillaUIPageProfileView_AmNats::QuadzillaUIPageProfileView_AmNats() { }
/* 002985a0 (96B) dtor (vtable; FUN_00295ee0 base; free-arg) */
long QuadzillaUIPageProfileView_AmNats::~QuadzillaUIPageProfileView_AmNats(short free) { }
/* 00298600 (84B) OnOpen (profile-fade FUN-002f58d0 (0, 0); FUN-002f59f0 (5);
     QuadzillaUIPages_internal_002960d0) */
void QuadzillaUIPageProfileView_AmNats::OnOpen(u64 self) { }
/* 00298640 (308B) OnMenu (only p2==0, +0x550 idle and widget-set idle;
     tab-char sub-ctx+0x17d:
     key-0x23: '02' -> goto 0x25; '01' -> goto 0x1b
     key-0x24: '02' -> goto 0x29; '01' -> goto 0x1f
     obj+0x3e0 = 1; FUN_00296e60 base) */
void QuadzillaUIPageProfileView_AmNats::OnMenu(u64 self, long p2, long p3) { }

/* QuadzillaUIPageProfileView_FreestyleEvent - 5 funcs (freestyle-event profile view)
 * globals: DAT_00404818 (cfg: +0x2c8 fs-box-obj (FUN-002f5c10/002f5c30/002f5c90
 *     /002f5b90/002f65b0 walker), +0x2cc ATV-store-obj (FUN-002f6d70/002f6d80/
 *     002f6ca0/002f6cf0), +0x55c profile (0x544 event-screen (+0x5d0/0x5d0+row*
 *     0xc locks, +0x6b0 units, +0x6bc label), 0x1a12 nav-byte); page: +0x234
 *     sub-ctx (+0x30 state, +0x17d tab-char), +0x248/0x24c widget-set, +0x550/
 *     0x3e0 dirty, +0x570-0x57c cpu/vec-args, +0x580 row-count, +0x584/0x588
 *     scroll-limits, +0x58c rows arr
 * tables: 0x433be0 (empty-name), 0x433be8 (name-id), 0x434d60 (locked-label),
 *     0x434558 (dist-arg), 0x434560 (meters-unit), 0x434568 (feet-unit), 0x430c
 *     60/0x4f76 (alloc-tag), 0x433dd0/0x406cf0 (tex-path)
 * constants: 0.3048 meter-to-feet
 * helpers: FUN-00295e80/00295ee0 (QuadzillaUIPageProfileView base), FUN-00296730
 *     (page-refresh), FUN-00296ca0/00297ea0/002999d0 (fs-box), FUN-00293bb0/
 *     00293ae0 (goto-screen + thunk), FUN-00234130/00234210/00234270/002344e0/
 *     002311d0/00231170/002313e0/002314b0/00232400/00231e80 (widget-hub), FUN-
 *     00233f60/00233f00/00233ce0 (mode-slots), FUN-002aec30 (rows-op), FUN_
 *     00189bf0 (set-label), FUN-00255180 (sfx), FUN-00321ff0 (fs-fetch),
 *     FUN-00151e10, FUN-00103ee0 (alloc), FUN-00103e70 free
 * vtable: 0x45adc0
 */

/* 00299040 (52B) ctor (FUN-00295e80 base; vtable 0x45adc0 at obj+8) */
QuadzillaUIPageProfileView_FreestyleEvent::QuadzillaUIPageProfileView_FreestyleEvent() { }
/* 00299080 (96B) dtor (vtable; FUN-00295ee0 base) */
long QuadzillaUIPageProfileView_FreestyleEvent::~QuadzillaUIPageProfileView_FreestyleEvent(short free) { }
/* 00299790 (572B) OnMenu (only p2 == 0 idle and widget-set idle (FUN-00234110);
     sub-ctx +0x17d tab-char: key-0x26 (scroll down): if f+0x588 limit-not-hit
     and mode != 2: FUN-002313e0 + FUN-00297ea0; FUN-002f5c30 cycle-until-sel
     (FUN-002f5c10); FUN-002999d0 refresh; page+0x3e0 = 1; key-0x25 (scroll up):
     f+0x584 mirrored (FUN-002f5c90 cycle); key-0x2a (mode-2 + tab-char '02'):
     FUN-00296ca0 + FUN-002999d0 refresh; FUN-00293ae0 thunk base) */
void QuadzillaUIPageProfileView_FreestyleEvent::OnMenu(u64 self, long p2, long p3) { }
/* 002999d0 (1632B) OnHeaderRefresh (fetch fs-hub ale (FUN-00321ff0 event-screen,
     FUN-002f65b0/002f5c10 args); widget-1 label = FUN-002f5b90 name; widget-3
     label = event-screen +0x5d0-slot lock (0x433be8 or 0x434d60); walk widget-
     8..17 (idx 8..10): if locked fan-mode view: child vptr+0x88/0x8c (hide
     labels); else rows: widget-9/0xd/0xb = row+0x18/0xc/0x1c (FUN-00189bf0);
     widget-0xf = row+4 * 0.3048 (if event-screen +0x6b0 not-set (metric)) via
     FUN-001039d0 (0x434558, 0x434560/0x434568); widget-0x11: if row-idx < 1:
     0x433be0 (empty) else FUN-002f6d70/002f6d80/002f6ca0/002f6cf0 ATV-arg (sel
     -rw): FUN-00189bf0 (name-tag); widget-8/9 vptr+0x88/0x80 or 0x8c/0x84
     menu-tab-anim modes) */
void QuadzillaUIPageProfileView_FreestyleEvent::OnHeaderRefresh(u64 self) { }
/* 002990e0 (1712B) OnOpen (QuadzillaUIPages_internal_002960d0-style: FUN-00293
     970 base; widget-2 phys FUN-002311d0/00233f60 (2); FUN-00233ce0 (1, 1, 0);
     widget-1 vptr+0xa4 (vec-arg) -> f+0x570-0x57c; FUN-00296730 refresh;
     if f+0x580 < 1: empty-mode (FUN-00231170/00233f00/00233f00-2x + widget-0x11
     -0x13/8-9 vptr+0x84/0x8c + FUN-002aec30 (0)); else FUN-002999d0; alloc f+
     0x580*4 (tag 0x430c60/0x4f76) -> f+0x58c rows (count 10 -> 1 else 0); if
     widget-0x11 +0xd4 empty: FUN-002aec30 (0); tab-char mode-show/hide (widget-
     0x12/0x13 vptr+0x84/0x8c or 0x80/0x88); fetch-walk (default refresh; walk
     fetch widget-0x12/0x13 by tab-char mode, '02'-mode -> widget-8/9 vptr+
     0x88/0x80 otherwise + widget-0x13 label = event-screen +0x6bc);
     main-availability == 0: vptr+0xec (100, 2, 0, player-obj); widget-0x1a
     label = event-screen + 9) */
QuadzillaUIPages_internal_002990e0(u64 self) { }

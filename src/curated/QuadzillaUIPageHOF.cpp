/* QuadzillaUIPageHOF - 5 funcs (hall-of-fame stats page)
 * tables: 0x434550 (rank-arg), 0x434558 (dist-arg), 0x434560 (meters-unit),
 *     0x434568 (feet-unit), 0x433be8 (name-tab), 0x434570 (page-id)
 * constants: 0.3048 meter-to-feet
 * helpers: FUN_0025be60/0025c090/0025c510/0025c750 (QuadzillaUIPage base),
 *     QuadzillaUIPages_internal_0025c1a0, FUN_0025d700, FUN_00151e10, FUN_002f
 *     5980/002f65b0/002f5c10 (profile-harvest), FUN_00331970 (fetch-hof-rows),
 *     FUN_00234210/00234130 (widget-fetch), FUN_00189bf0, FUN_001039d0 (mem-init),
 *     FUN_00103e70 free
 * vtable: 0x45c510
 */

/* 00283140 (1124B) OnOpen/PopulateStats (FUN-002f5980 mode-harvest (stats);
     FUN-002f65b0/002f5c10 mode-args; FUN-00331970 (page+0x560, args) -> rows;
     loop 3 ranks: FUN-1039d0 (rank-i+1 + row+0x20 name) + (row+0x14 name-tag) +
     dist (+0x68/0x5c); widget-fetch-id 6..10 / 4..5 / 3 etc labels via pattern
     4/widget-row-set 0x4?? disp-roll; bonus: best-height (pfVar2+0x13/0x12) and
     best-time (pfVar2+1) row0 + height-in-units * 0.3048 else raw; metric/im-
     perial unit string 0x434560/0x434568) */
void QuadzillaUIPageHOF::OnOpenPopulate(u64 self) { }
/* 002835b0 (60B) ctor (FUN_0025be60 base; vtable 0x45c510 at obj+8;
     obj+0x3e4 = 1) */
QuadzillaUIPageHOF::QuadzillaUIPageHOF() { }
/* 002835f0 (96B) dtor (vtable; FUN_0025c090 base) */
long QuadzillaUIPageHOF::~QuadzillaUIPageHOF(short free) { }
/* 00283650 (72B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN_0025d700
     (0x434570); FUN_00151e10 (0x414, 0)) */
u64 QuadzillaUIPageHOF::OnSwitch(u64 self) { }
/* 002836a0 (376B) OnMenu (idle + p2==0: keys 0x26/0x25 -> page 0x3e0 = 1;
     key-0x29: vptr+0xc8 (1) + page+0x37c = 0 + 0x3e0 = 1; key-0x2a: page +0x3e0
     = 1 and widget-idx 4->vptr+0xc4 (0x12/0x10/0xf/0xe, 1, 1) variants (1Fonts
     lVar1 mode-4/3/2/1: 0x12/0x10/0xf/0xe else page+0x3e0 = 0); FUN-0025c510
     base) */
void QuadzillaUIPageHOF::OnMenu(u64 self, long p2, long p3) { }

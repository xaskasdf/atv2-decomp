/* QuadzillaRadar - 12 funcs (race radar/compass overlay)
 * globals: DAT_00404818 (cfg: +0x298 event-screen (+0x10 count, +0x554 presence,
 *     +0x7d8 in-event)); iRam004a97c8 (alt-flag); auRam004a9540 (compass-vec);
 *     s_CompassBkg_0043b110 / s_CompassArrow_0043b120 / s_RadarIcon_Racer_0043b100
 * mem-tags: 0x43adf0/0xdfb-0xe60, 0x43b130/0x43b138 (pool-hooks)
 * fields: f+0x3c event-ctx, +0x40 overlay-mgr, +0x44 slot-idx, +0x4c bit0 active,
 *     +0x50 bkg-sprite, +0x54 arrow-sprite, +0x58-0x68 racer-icons (5),
 *     +0x6c obj-icons arr, +0x70 cam-player, +0x78 racer-list, +0x80/0x94/0x98
 *     lists, +0x8c icon-list, +0x9c cap, +0xa0 ptr-obj, +0xa4 icon-count,
 *     +0xb0/0xb4 center, +0xc0 scale, +0xc4 radius (= dist * 66 / 2)
 * constants: colors 0xff0000/0xff/0xff00/0xffff00/0xffffff/0xff808080
 * helpers: FUN-001062e0 (event-base), FUN-002b48b0/002b47f0/002b4bd0 (PSX-screen
 *     -obj), PSXScreenObjects_internal_002b4920, QuadzillaOverlayManager_internal_
 *     002ef6f0, FUN-002e06c0/002e0500 (display-obj base), FUN-002eb850/002eb6c0/
 *     002eb5c0/002eb6e0/002eb7d0/002eb9b0 (icon-lists), FUN-002d17c0 (list-arg),
 *     FUN-0036fcd0/003703a8/0036fd20 (pool-hooks), FUN-001ab6b0 (atan2), FUN_
 *     001ab3c0 (sincos), FUN-00103e30/00103d80/00103df0/00103f20/00103e70 (alloc/
 *     free), ContainerList_internal (helpers)
 * vtable: 0x45ed60
 */

/* 002e1520 (124B) Respawn (walk event-ctx +0x1c rows (+0x18 arr): child vptr+8
     (child, 0); FUN-001062e0 base) */
void QuadzillaRadar::Respawn_002e1520(u64 self) { }
/* 002e6dd0 (176B) SetScale (arg-1 -> bkg/arrow +0x2c + f+0xc4 radius = dist*66/2
     + f+200 (0xc8) = f+0xc0 / radius; walk 5 racer-icons +0x58-0x68 +0x2c;
     walk f+0xa4 obj-icons +0x2c) */
void QuadzillaRadar::SetScale_002e6dd0(float dt, int self) { }
/* 002e6e80 (1780B) Tick (if f+0x4c bit0 active: VU0 normalize cam-player fwd
     (f+0x70 -> +0x740); FUN-001ab6b0 atan2 vs auRam004a9540 -> arrow rot (+0x50
     +0x30); FUN-002b4bd0 refresh bkg/arrow; walk racers (f+0x78 list, bit0-
     active (child+0x29)): delta-pos (f+0x720-0x728); dist/radius clamp; VU0
     rel-angle vs fwd (FUN-001ab6b0 + _vopmula/_vopmsub); FUN-001ab3c0 sincos ->
     icon x/y = center + rel * (f+0xb0/0xb4); refresh icon; walk obj-icons (f+
     0x8c): same math -> icons (f+0x6c arr); goal-ptr (f+0xa0): same math +
     sprite-rot diff (f+0x6c[0] +0x30 = arrow-rot - goal-rot)) */
u64 QuadzillaRadar::Tick_002e6e80(int self) { }
/* 002e7580 (8B) AddIcon (list f+0x8c add (param-2) via FUN-002eb9b0; return ok) */
u32 QuadzillaRadar_AddIcon_002e7580(int self, u32 p2) { }
/* 002e7590 (120B) SetIcons (FUN-002eb6e0 clear; walk arg-2 list (FUN-002d17c0):
     FUN-002eb5c0 (icon-obj +0x30)) */
void QuadzillaRadar_SetIcons_002e7590(int self, u64 p2) { }
/* 002e7610 (196B) SetIconsFromEvent (FUN-002eb6e0 clear; walk event-ctx +0x3d0
     fans (+0x34 arr): FUN-0036fcd0/FUN-003703a8 (0x43b130) pool-check: FUN-
     002eb5c0 (fan +0x30)) */
void QuadzillaRadar_SetIconsFromEvent_002e7610(int self, int event) { }
/* 002e76e0 (184B) SetIconColors (walk event +0x1c0 rows (+0x1cc arr stride 0x20
     ): color by row-val (3: 0xffff00, 2: 0xff00, 1: 0xff, 0: 0xff0000, else
     0xffffff) -> icon f+0x6c[i] +0x14) */
void QuadzillaRadar_SetIconColors_002e76e0(int self, int event) { }
/* 002e77a0 (72B) SetGoalPtr (f+0xa0 = p2 + 0x1d8; walk goal-chain (+0x14)) */
void QuadzillaRadar_SetGoalPtr_002e77a0(int self, int p2) { }
/* 002e77f0 (212B) SetIconsFiltered (FUN-002eb6e0 clear; if event +0x1cc[0x30]
     == 0: walk +0x3d0 fans (+0x34 arr): FUN-0036fd20 (0x43b138, 6) pool-check
     + child+0x29 bit0: FUN-002eb5c0 (fan +0x30)) */
void QuadzillaRadar_SetIconsFiltered_002e77f0(int self, int event) { }
/* 002e6790 (336B) dtor (vtable 0x45ed60; release bkg/arrow/5-racer-icons/obj-
     icons via FUN-002b48b0; free f+0x6c arr (0x43adf0/0xde7); FUN-00103f20 (f+
     0x94/0x80 lists); FUN-002e0500 base; free-arg) */
long QuadzillaRadar::QuadzillaRadarDelThis(short free) { }
/* 002e68e0 (984B) ctor-full (if f+0x44 == -1: = 9; FUN-002e06c0 (display-load);
     alloc bkg (0x43adf0/0xdfb) + arrow (0xdfc) via FUN-002b47f0 -> f+0x50/0x54;
     PSXScreenObjects_internal_002b4920 (s_CompassBkg_0043b110 / s_CompassArrow_
     0043b120) + QuadzillaOverlayManager_internal_002ef6f0; arrow color by arg-5
     (0: 0xff0000, 1: 0xff, 2: 0xff00, else 0xffff00); f+0x70 = event-racer (arg-
     7 +0x34 [arg-5]); walk event +0x88 racers: skip own (+0x554-presence check
     cfg+0x7d8): QuadzillaOverlays_internal_002e6cc0 (icon per-racer, color by
     idx or 0xffffff); if arg-8 > 0: f+0xa4 = arg-8; alloc icon-arr (0x43adf0/
     0xe3d) -> f+0x6c; walk: alloc icon (0xe41) + FUN-002b47f0 + overlay-mgr +
     PSXScreenObjects (param-9); f+0xc0 = param-1 scale; player-count (cfg+0x298
     +0x10) 2: FUN-002e6dd0 (0.75) else (0.67)) */
QuadzillaOverlays_internal_002e68e0(u32 scale, u64 self, u64 p3, u64 p4, int p5, int p6, int p7, long p8, u64 p9) { }
/* 002e6cc0 (180B) AddRacerIcon (FUN-002eb7d0 grow f+0x78; alloc icon (0x43adf0/
     0xe60) via FUN-002b47f0 -> f+0x58 [count-1]; PSXScreenObjects (s_RadarIcon_
     Racer_0043b100) + overlay-mgr; icon +0x14 = param-3 color) */
void QuadzillaOverlays_internal_002e6cc0(int self, u64 p2, u32 p3) { }

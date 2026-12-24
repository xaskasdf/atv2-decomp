/* QuadzillaCountdownOverlay - 26 funcs (race countdown + race-status overlay)
 * globals: DAT-00404818; (none direct beyond base)
 * fields: f+0x3c display-rows (4x), +0x40 event-ctx (+0x148/0x14c sub-anims),
 *     +0x50 state (0..4 = GO/1/2/3/wait), +0x54 pending, +0x58 flash (1.0),
 *     +0x5c/0x60/0x68/100 (0x64) colors, +0x78 racer-list, +0x8c icon-list,
 *     +0x94/0x98 lists, +0xa0 goal-ptr
 * vtables: 0x45ece0 (countdown), 0x45ed60 (radar-family)
 * helpers: FUN-002e0480/002e0500/002e06c0 (display-obj base), FUN-002e1520 (radar
 *     -respawn), FUN-002eb640 (icon-copy), FUN-002eb850/002eb6c0/002eb5c0/002eb6
 *     e0/002eb7d0/002eb9b0 (icon-lists), FUN-002e2cf0/002e3080 (info-text msg),
 *     FUN-0020e780 (close), FUN-00103e30/002b47f0/002b48b0/00103d80/00103df0/
 *     00103f20/00103e70 (alloc/free), PSXScreenObjects_internal_002b4920,
 *     QuadzillaOverlayManager_internal_002ef6f0, FUN-0036fcd0/003703a8/0036fd20
 *     (pool-hooks), s_RadarIcon_Racer_0043b100
 */

/* 002e78d0 (12B) CopyIcons (FUN-002eb640 (f+0x8c, arg-2 + 0x30)) */
void QuadzillaCountdownOverlay_CopyIcons_002e78d0(int self, int p2) { }
/* 002e78e0 (84B) ctor (FUN-002e0480 base; vtable 0x45ece0 at obj+8; f+0x50-0x58
     = 0; f+0x5c-0x68 = -1) */
QuadzillaCountdownOverlay::QuadzillaCountdownOverlay() { }
/* 002e7940 (96B) dtor (vtable; FUN-002e0500 base; free-arg) */
long QuadzillaCountdownOverlay::~QuadzillaCountdownOverlay(short free) { }
/* 002e7d00 (1216B) TickFlash (if f+0x54 pending: per-state (4/3/2/1/0): flash 4
     rows (f+0x3c rows, child[2]-vptr+0x14 (child, color f+0x5c/0x60/100 (0x64)/0x68
     per-row per-state cascade)); f+0x58 = 1.0; event-ctx +0x14c/+0x148 [f+0x50]
     sub-anim vptr+0x1c (0); f+0x54 = 0; FUN-0020e780 (0); FUN-002e1520 (radar
     -respawn)) */
void QuadzillaCountdownOverlay::TickFlash_002e7d00(u64 self) { }
/* 002e81d0 (32B) OnLeave-a (short) */
void QuadzillaCountdownOverlay_OnLeaveA_002e81d0(u64 self) { }
/* 002e81f0 (112B) OnLeave-b (release lists) */
void QuadzillaCountdownOverlay_OnLeaveB_002e81f0(u64 self) { }
/* 002e8260 (188B) SetIconsFromEvent (racer-icon add per event-ctx) */
void QuadzillaCountdownOverlay_SetIcons_002e8260(u64 self) { }
/* 002e8320 (96B) SetGoalPtr (f+0xa0 walk) */
void QuadzillaCountdownOverlay_SetGoalPtr_002e8320(int self, int p2) { }
/* 002e8380 (564B) SetIconColors (walk +0x1cc rows: colors by row-val (3: yellow
     0xffff00, 2: green 0xff00, 1: blue 0xff, 0: red 0xff0000, else white) -> f+
     0x6c [i] +0x14) */
void QuadzillaCountdownOverlay_SetIconColors_002e8380(int self, int p2) { }
/* 002e85c0 (768B) SetIconsFiltered (FUN-0036fd20 pool-filter per fan) */
void QuadzillaCountdownOverlay_SetIconsFiltered_002e85c0(int self, int p2) { }
/* 002e88c0 (328B) AddRacerIcon (FUN-002eb7d0 grow + alloc (0x43adf0/0xe60) +
     PSXScreenObjects (s_RadarIcon_Racer) + color arg) */
void QuadzillaOverlays_internal_002e88c0(int self, u64 p2, u32 p3) { }
/* 002e8a10 (1064B) ctor-full (FUN-002e06c0 + bkg/arrow sprites + racer-walk
     icons + obj-icons + scale by player-count) */
QuadzillaOverlays_internal_002e8a10(u32 scale, u64 self, u64 p3, u64 p4, int p5, int p6, int p7, long p8, u64 p9) { }
/* 002e8e40 (312B) Tick-radar (cam-relative icon x/y via FUN-001ab6b0 atan2 + FUN
     -001ab3c0 sincos, radius clamp f+0xc4) */
u64 QuadzillaCountdownOverlay_TickRadar_002e8e40(int self) { }
/* 002e8f80 (148B) SetScale (f+0xc4 = dist * 66 / 2 + per-icon +0x2c) */
void QuadzillaCountdownOverlay_SetScale_002e8f80(float dt, int self) { }
/* 002e9020 (228B) Respawn (walk event-ctx rows + FUN-001062e0 base) */
void QuadzillaCountdownOverlay_Respawn_002e9020(u64 self) { }
/* 002e94a0 (112B) AddIcon (list f+0x8c add) */
u32 QuadzillaCountdownOverlay_AddIcon_002e94a0(int self, u32 p2) { }
/* 002e9510 (308B) SetIcons (FUN-002eb6e0 clear + walk arg-list) */
void QuadzillaCountdownOverlay_SetIcons_002e9510(int self, u64 p2) { }
/* 002e9650 (88B) dtor-lite (release lists + FUN-002e0500 base) */
long QuadzillaCountdownOverlay_DtorLite_002e9650(long self, short free) { }
/* 002e96b0 (304B) RespawnAlt (FUN-002e4000-style reset + base) */
void QuadzillaCountdownOverlay_RespawnAlt_002e96b0(u64 self) { }
/* 002e97f0 (56B) SetIcons2 (small list-set) */
void QuadzillaCountdownOverlay_SetIcons2_002e97f0(int self, int p2) { }
/* 002e9830 (240B) ShowMsg (FUN-002e2cf0-style msg-push (fade, hold, str)) */
void QuadzillaCountdownOverlay_ShowMsg_002e9830(u64 self) { }
/* 002e9920 (100B) TickFlash-lite (small state-tick) */
void QuadzillaCountdownOverlay_TickLite_002e9920(float dt, u64 self) { }
/* 002e9990 (96B) OnSelAnim (per-row accept-anim) */
void QuadzillaCountdownOverlay_OnSelAnim_002e9990(u64 self) { }
/* 002e99f0 (668B) SetState (arg-2 state + colors + f+0x54 pending + sfx) */
void QuadzillaCountdownOverlay_SetState_002e99f0(u64 self) { }
/* 002e79a0 (860B) QuadzillaOverlays_internal_002e79a0 ctor-alt (display-load +
     per-row sprites (colors + labels) + icons) */
QuadzillaOverlays_internal_002e79a0(u64 self, u64 p2, u64 p3, u32 p4) { }
/* 002e9110 (900B) QuadzillaOverlays_internal_002e9110 ctor-radar (bkg/arrow/
     racer-icons/obj-icons/scale, mirror of Radar 002e68e0) */
QuadzillaOverlays_internal_002e9110(u32 scale, u64 self, u64 p3, u64 p4, int p5, int p6, int p7, long p8, u64 p9) { }

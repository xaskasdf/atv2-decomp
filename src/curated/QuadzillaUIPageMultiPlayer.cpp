/* QuadzillaUIPageMultiPlayer - 10 funcs (multiplayer lobby join-ui)
 * globals: DAT_00404818 (cfg: +0x2ac sfx); page: +0x26c sub-obj (mgr vptr+
 *     0x90/0x98 walker), +0x550 idle, +0x3e0 dirty, +0x55c profile, +0x560
 *     cursor-arg, +0x568 pool-arg, +0x664-0x684 join-flags (8 slots, -1 as-last-sel),
 *     +0x690 fade-timer, +0x688 dirty
 * tables: 0x433a88, 0x433a90 (s_ui_frontend_video / s_ui_frontend_textures
 *     __00406cf0 tablet), 0x433aa8 (join-arg)
 * constants: 0.8 majority-threshold, 3.0 max-timer, 255.0
 * helpers: FUN-0025be60/0025c090/0025c510/0025c750/0025c680/0025c1a0/0025d430
 *     (QuadzillaUIPage base), FUN-00234210/00234130 (widget-fetch), FUN-001039
 *     d0 (mem-init), FUN-0036fa00 (string-copy), FUN-0025ba00?, FUN-00302fa0
 *     (pool-arg), FUN-00165c40/00168120/00165c4a (base-args), FUN-002ef480/
 *     002e960 (overlays), FUN-0030de10/0030df00 (fp-fan), clock seed via iRam-
 *     00461748 + FUN-00376c30/0036e788 (cRam00460f80 gate)
 * vtable: 0x45cd30 (mp-join; 0x45cc30 = get-mp version)
 */

/* 00266630 (164B) ctor (FUN_0025be60 base; vtable 0x45cd30 at obj+8;
     obj+0x3e4 = 0; obj+0x688 = 0; FUN_0036fa00 (obj+0x560, 0x433a88); obj+
     0x664-0x680 = 0; obj+0x684 = -1) */
QuadzillaUIPageMultiPlayer::QuadzillaUIPageMultiPlayer() { }
/* 002666e0 (116B) dtor (vtable; FUN-0036fa00 (0x406cf0, obj+0x560 clear-path);
     FUN-0025c090 base) */
long QuadzillaUIPageMultiPlayer::~QuadzillaUIPageMultiPlayer(short free) { }
/* 00266760 (44B) OnSwitch (QuadzillaUIPages_internal_0025c1a0 only) */
u64 QuadzillaUIPageMultiPlayer::OnSwitch(u64 self) { }
/* 00266790 (108B) OnRefresh (FUN-0025d430 refresh; FUN-0036fa00 (0x406cf0,
     obj+0x560 tex-path-swap); copy s_ui_frontend_video__00433a90 into s_ui_
     frontend_textures__00406cf0 (12 u32s from 0x8..0x12); FUN-00266800 inner
     -refresh; obj+0x690 = 0x40400000 (3.0 timer)) */
void QuadzillaUIPageMultiPlayer::OnRefresh_00266790(u64 self) { }
/* 00266800 (680B) AssignSlot (count-empty join-flags f+0x664-0x680; if all-empty:
     clear 8; skip-last-sel (f+0x684) and occupied slots, walk 8 slots by
     FUN-0036e7a0 rand (iRam-00461748 clock-seed, 10-tries) + else all-slot walk;
     if last-slot: f+0x684 = free-idx; set *f+0x664+idx*4 = 1; FUN-1039d0 (0x433
     aa8, idx+1); vptr+0x8c (name, 0); if obj+0x26c sub-obj: sub vptr+0x8c (100
     tag-refresh)) */
void QuadzillaUIPageMultiPlayer::AssignSlot_00266800(u64 self) { }
/* 00266ab0 (120B) OnMenu (idle and p2==0: vptr+0xc8 (1); obj+0x688 = 1;
     FUN-0025c510 base) */
void QuadzillaUIPageMultiPlayer::OnMenu(u64 self, long p2, u64 p3) { }
/* 00266b30 (188B) Tick (if obj+0x688 == 0 and sub-obj vptr+0x98 == 0 x2:
     FUN-00266800 refresh; obj+0x690 timer counts down (clear when <= 0);
     FUN-0025c750 base-tick) */
QuadzillaUIPageMultiPlayer::Tick(float dt, u64 self) { }
/* 00266bf0 (260B) OnFadeTick (fade = 1.0 - obj+0x690 / 3.0 (0..1) * 255.0; widget
     -1 vptr+0xac (fade); FUN-0025c680 base-refresh) */
void QuadzillaUIPageMultiPlayer::OnFadeTick(u64 self) { }
/* 00266d00 (48B) OnSubRelease (if obj+0x26c: sub vptr+0x90) */
void QuadzillaUIPageMultiPlayer::OnSubRelease(int self) { }
/* 00266d30 (76B) ctor-alt (FUN-0025be60 base; vtable 0x45cc30 at obj+8;
     FUN-00302fa0 (obj+0x568); obj+0x3e4 = 1) */
QuadzillaUIPageMultiPlayer::OnMenuAlt_00266d30(u64 self) { }
/* 002-aux: (none); vtable ref from 0025be60 */

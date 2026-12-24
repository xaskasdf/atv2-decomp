/* QuadzillaUIPageChampionship - 33 funcs (championship hub/events/standings)
 * globals: DAT_00404818 (cfg: +0x2c8 champ-obj (FUN-002f5980/002f5b90/002f5c10
 *     /002f63c0/002f65b0 walker), +0x2ac sfx, +0x55c profile (0x544 event-screen
 *     locks, 0xe80 tab-stats (stride 0x7c), +0x17f0/0x1830 (profile-name bufs),
 *     0x1a12 nav)); page: +0x234 sub-ctx, +0x264 player-obj, +0x248 widget,
 *     +0x3e0/0x42c/0x428 slots, +0x550 idle, +0x560 mode, +0x568/0x564 timers,
 *     +0x570-0x5xx rows
 * tables: 0x433b80/0x433ba0 (locked/open-labels), 0x433be8/0x433be0 (name/empty),
 *     0x434558/0x434560-8 (dist/units)
 * helpers: FUN-0025be60/0025c090/0025c510/0025c680/0025c750/0025d700/0025d430/
 *     0025c1a0 (QuadzillaUIPage base), FUN-00233ae0/00233ca0/00233ce0/00233f60/
 *     00233f00 (mode-slots), FUN-00234130/00234110/00234210/00234270/002344e0/
 *     00231e80 (widget-hub), FUN-00189bf0 (set-label), FUN-00255180 (sfx), FUN_
 *     00151e10, FUN-002646e0 (page-mgr), FUN-002f58d0/002f59f0 (profile-fade),
 *     FUN-0021ead0 (mgr-sync), FUN-001039d0/00103f20/00103e70 (alloc/free),
 *     FUN-0036fa00/0036f6b0/0036fb98 (strings)
 * vtable: (page-obj +8 vptr+0xc4/0xc8/0xec/0xf0/0x104; widget vptr+0x18/0x80-
 *     0x8c-0x88-0x84-0xac)
 */

/* 00269930 (136B) RefreshName (if FUN-002f63c0 (champ-mode) == 1: widget-2-1
     label = profile+0x17f0 else +0x1830) */
void QuadzillaUIPageChampionship::RefreshName_00269930(u64 self) { }
/* 002699c0 (80B) RefreshRaceName (widget-2-1 label = FUN-002f5b90 race-name) */
void QuadzillaUIPageChampionship::RefreshRaceName_002699c0(u64 self) { }
/* 00269a10 (80B) RefreshChampName (widget-1-1 label = FUN-002f5980 champ-name) */
void QuadzillaUIPageChampionship::RefreshChampName_00269a10(u64 self) { }
/* 00269a60 (480B) RefreshTabs (RefreshChampName; widget-2-3-1/2; by FUN-002f65b0
     mode: not-3/2: FUN-00233f60 (6, 4) + 00233f00 (3) + page+0x560 = 1 + labels
     0x433ba0 + RefreshName + FUN-00269c40; mode-3: tab-idx (profile+0xe80+mode
     *0x7c) vs FUN-002f5c10 sel: if last: FUN-00233f60 (4) + 00233f00 (6) + mode
     = 0 else (6/4/mode 0); labels 0x433b80; RefreshRaceName + FUN-0026a010) */
void QuadzillaUIPageChampionship::RefreshTabs_00269a60(u64 self) { }
/* 00269c40 (976B) ChampModeRefresh (walk champ-tabs rows + labels + locks (per
     FUN-002f63c0 mode-1) + FUN-00233ce0 args) */
void QuadzillaUIPageChampionship::ChampModeRefresh_00269c40(u64 self) { }
/* 0026a010 (1268B) EventModeRefresh (walk event rows: labels/locks per tab-idx;
     standings preview) */
void QuadzillaUIPageChampionship::EventModeRefresh_0026a010(u64 self) { }
/* 0026a510 (228B) OnSelAnim-a (per-row accept-highlight anim) */
void QuadzillaUIPageChampionship::OnSelAnimA_0026a510(u64 self) { }
/* 0026a600 (172B) OnSelAnim-b (mirror) */
void QuadzillaUIPageChampionship::OnSelAnimB_0026a600(u64 self) { }
/* 0026a6b0 (100B) OnTick-lite (timer/anim tick) */
void QuadzillaUIPageChampionship::TickLite_0026a6b0(u64 self) { }
/* 0026a720 (2056B) OnMenu (main key-dispatch: dpad/lb/rb across champ/event tabs;
     sel -> FUN-00233ae0 page-transitions; back vptr+0xc8; save-check path) */
void QuadzillaUIPageChampionship::OnMenu_0026a720(u64 self, long p2, u64 p3) { }
/* 0026af30 (2160B) StandingsRefresh (walk standings rows: name/time/points
     labels per event-tab) */
void QuadzillaUIPageChampionship::StandingsRefresh_0026af30(u64 self) { }
/* 0026b7a0 (704B) EventRowsCommit (commit selection: FUN-00233ce0 + vptr+0xc4
     fwd + page-mgr sync) */
void QuadzillaUIPageChampionship::EventRowsCommit_0026b7a0(u64 self) { }
/* 0026ba60 (4224B) OnOpen (full hub refresh: FUN-0025d430; tabs + rows + standings
     + preview + locks + fade (FUN-002f58d0) + FUN-0021ead0 (mgr)) */
void QuadzillaUIPageChampionship::OnOpen_0026ba60(u64 self) { }
/* 0026cae0 (1324B) OnFadeRefresh (per-slot fade + label refresh) */
void QuadzillaUIPageChampionship::OnFadeRefresh_0026cae0(u64 self) { }
/* 0026d010 (316B) OnConfirmResult-a (widget anim confirm) */
void QuadzillaUIPageChampionship::OnConfirmResultA_0026d010(u64 self) { }
/* 0026d150 (316B) OnConfirmResult-b (mirror) */
void QuadzillaUIPageChampionship::OnConfirmResultB_0026d150(u64 self) { }
/* 0026d290 (652B) EventRowRefresh-a (single event-row labels + lock-icon) */
void QuadzillaUIPageChampionship::EventRowA_0026d290(u64 self) { }
/* 0026d520 (652B) EventRowRefresh-b (mirror) */
void QuadzillaUIPageChampionship::EventRowB_0026d520(u64 self) { }
/* 0026d7b0 (816B) PointsTableRefresh (walk points-table rows) */
void QuadzillaUIPageChampionship::PointsRefresh_0026d7b0(u64 self) { }
/* 0026dae0 (988B) StandingsRowRefresh (single standings-row: name/points via
     FUN-00189bf0 + FUN-1039d0) */
void QuadzillaUIPageChampionship::StandingsRow_0026dae0(u64 self) { }
/* 0026dec0 (148B) OnLeave (screensaver/mgr-release hooks) */
void QuadzillaUIPageChampionship::OnLeave_0026dec0(u64 self) { }
/* 0026df60 (964B) ChampRowRefresh (single champ-row refresh) */
void QuadzillaUIPageChampionship::ChampRow_0026df60(u64 self) { }
/* 0026e330 (980B) ChampCommit (champ-select commit + save-path + fwd) */
void QuadzillaUIPageChampionship::ChampCommit_0026e330(u64 self) { }
/* 0026e710 (156B) OnSelAnim-c (small) */
void QuadzillaUIPageChampionship::OnSelAnimC_0026e710(u64 self) { }
/* 0026ea10 (148B) OnSelAnim-d (small) */
void QuadzillaUIPageChampionship::OnSelAnimD_0026ea10(u64 self) { }
/* 0026eab0 (872B) DifficultyRefresh (per-difficulty widget rows) */
void QuadzillaUIPageChampionship::DifficultyRefresh_0026eab0(u64 self) { }
/* 0026ee20 (132B) OnTick-lite2 (timer/anim) */
void QuadzillaUIPageChampionship::TickLite2_0026ee20(u64 self) { }
/* 0026eeb0 (1728B) OnMenu-ConfirmResult-shared (big post-confirm: save-checks
     (FUN-00323a20-style), labels, page-fades) */
void QuadzillaUIPageChampionship::ConfirmShared_0026eeb0(u64 self, long p2, u64 p3) { }
/* 0026f570 (272B) TrackPreviewRefresh (track-name/preview labels) */
void QuadzillaUIPageChampionship::TrackPreview_0026f570(u64 self) { }
/* 0026f680 (336B) OnFadeInit (per-slot fade-args init) */
void QuadzillaUIPageChampionship::OnFadeInit_0026f680(u64 self, u64 p2, long p3) { }
/* 0026f7d0 (540B) OnSelAnim-shared (accept-anim helper) */
void QuadzillaUIPageChampionship::SelAnimShared_0026f7d0(u64 self) { }
/* 0026f9f0 (772B) OnMenuEnd (FUN-0025c680-style menu-end sync) */
void QuadzillaUIPageChampionship::OnMenuEnd_0026f9f0(u64 self) { }
/* 0026e7b0 (608B) QuadzillaUIPages_internal_0026e7b0 shared (OnOpen-args: widget
     -1 vptr+0xa4 vec-fetch + FUN-0021ead0 + main-availability check + vptr+0xec
     (100, 2, 0, player-obj)) */
void QuadzillaUIPages_internal_0026e7b0(u64 self) { }

/* QuadzillaUIPageATVRiderSelect - 32 funcs (ATV/rider select hub + gear preview)
 * globals: DAT_00404818 (cfg: +0x2ac sfx, +0x2b0 (screensaver-ctx +0xb4), +0x2c8
 *     fs-obj (FUN-002f65b0/002f5980/002f5b90/002f63c0 walker), +0x2cc ATV-store
 *     (FUN-002f6c60/002f6ca0/002f6d70/002f7820), +0x2d0 gear-store (FUN-002f7760
 *     /002f7850), +0x55c profile (0x1a08/0x1a0c/0x1a0f modes, 0x544 event-screen
 *     locks +0x590-0x5c8, +0x12 byte, +0x5c8)); DAT_00408398/004083a0 (+0x1c
 *     tables), iRam0047d700 (cam-args +0x40/0x50-0x58), uRam004a7d10-0x1c (vec)
 * page: +0x234 sub-ctx (+0x30 state, +0x17c/0x180 mode), +0x264 player-obj,
 *     +0x3e0/0x42c/0x428 slots, +0x550 idle, +0x55c profile, +0x79c/0x7a8/0x7ac
 *     labels, +0x7b0/0x7b4 (tex-pair), +0x8e0-0x8f8/0x978-0x998 rows, +0x930
 *     preview-flag, +0x934/0x938-0x974 cam-vecs, +0x9a0-0x9f0 (4x vec+flags),
 *     +0x9e4-0x9ec per-slot flags
 * tables: 0x433c88/0x433f80/0x433f88 (header-labels), 0x433ff0 (%d,%d-str),
 *     0x433dd0/0x407350 (tex-path), 0x434d30 (ext)
 * helpers: FUN-0025be60/0025c1a0/0025d430/0025c510 (p), FUN-00233ca0/00233ce0/
 *     00233ae0 (mode-sel), FUN-00234210/00234270/00234110/002344e0 (widget-fetch),
 *     FUN-00189bf0, FUN-00255180 (sfx), FUN-001d3e20 (screensaver), FUN-002f6c60/
 *     002f6ca0/002f6d70 (ATV-store), FUN-002f7760/002f7820/002f7850 (gear-store),
 *     FUN-002ff360/002ff570 (path-args), FUN-0036fa00/0036fb98/0036cb20 (strings),
 *     FUN-001039d0/00103f20/00103e70 (alloc/free), FUN-0036c968 (copy), FUN_
 *     00275630/00275ee0 (gear-check), FUN-002760e0/00276380/00277150/00277440/
 *     002774d0 (preview-args), FUN-002718a0/002719f0 (cam-fetch)
 * vtable: (page-obj +8 vptr+0x104/0xa0/0xa8/0x8c; widget vptr+0x30/0x48/0x4c/0x10)
 */

/* 00270b20 (64B) OnLeave (if sub-ctx +0x184 == 5 (gear-mode): FUN-001d3e20
     (screensaver-restore, 500, 0)) */
void QuadzillaUIPageATVRiderSelect::OnLeave_00270b20(int self) { }
/* 00270b60 (3380B) OnOpen (if profile +0x1a0c == 4: ATV-cycle skip locked (walk
     FUN-002f6d70/002f6c60 until not -2/-3-relative and not +0x5c8-lock);
     FUN-002f6ca0 name-snapshot + FUN-1039d0 (0x433dd0/0x407350 path) + ext-
     strip (FUN-0036fb98/0036cb20); FUN-002ff360/002ff570 (path-args); page+
     0x7b8/0x978 = 0; FUN-0025d430 refresh; ATV-lock cascade: FUN-00233ce0 tab
     select (2: ATV +0x5c8; 4: gear-1 +0x598; 7: gear-0 +0x590; 8: gear-4 +0x5b0
     ; 9: gear-2 +0x5a0; 10: gear-3 +0x5a8; else 1); if sub-ctx +0x180 == -1: = 2
     ; FUN-0036fa00 (page+0x79c, event-screen); header-label: profile-0x1a0c-2:
     0x433c88 else by FUN-002f65b0 mode (8/7/6/5/4/0xf/1/0: 0x433f80 else 0x433f88
     ); FUN-002751e0 header; FUN-002757c0 (0, 0); vptr+0x104 (0); clear rows (f+
     0x8e0-0x8f8/0x978-0x998/0x97c/0x98c); copy uRam004a7d10-0x1c vec into f+
     0x9a0-0x9dc (4x) + zero f+0x9e4-0x9f0; FUN-00233ca0 (2, sel+1); FUN-002f7850
     gear-check: FUN-00233ca0 (3, 2-or-1); player-obj-mode 2: FUN-00277440 else
     FUN-002774d0; FUN-00276380/002760e0 (4, 0, 0) previews; if player-mode not 1
     /2: FUN-00276380 (1, 0, 0) + FUN-002760e0 (3, 0, mode-2); f+0x930 = 0;
     per-player-mode gear-check (FUN-00275630/00275ee0): f+0x930 = 1 if none;
     else widget-0 vptr+0x8c/0x84/0x8c/0x84 anim; cam-fetch: iRam0047d700 +0x50-
     0x58 -> f+0x938-0x940, +0x40->+0x3c-0x44 -> f+0x958-0x960; FUN-002718a0 (x2
     -> f+0x948-0x954/0x968-0x974); if f+0x930 == 0: *f+0x934 = 1.0 + f+0x9e4 =
     0 else 0/1; FUN-002719f0 (0, self); walk rows f+0x7d0/0x7c0/0x634-0x638:
     ** = 1.0-vecs + row-copy by-slot) */
void QuadzillaUIPageATVRiderSelect::OnOpen_00270b60(u64 self) { }
/* 002718a0 (332B) CamQuatFetch (vec-arg -> quat out via FUN-tables) */
void QuadzillaUIPageATVRiderSelect::CamQuatFetch_002718a0(u64 *out, u64 self, int *arg) { }
/* 002719f0 (700B) CamApply (walk 4-slot cam-vecs (f+0x9a0-0x9f0): apply to
     preview-models (vptr-call per-slot)) */
void QuadzillaUIPageATVRiderSelect::CamApply_002719f0(u64 arg, u64 self) { }
/* 00271cb0 (544B) PreviewTick-a (walk rows f+0x8e0-0x8f8/0x978-0x998; vptr-anim
     per-slot (rotate preview models)) */
void QuadzillaUIPageATVRiderSelect::PreviewTickA_00271cb0(u64 self) { }
/* 00271ed0 (2324B) OnMenuRefresh (big widget-anim refresh: rows + header + tabs
     per player-mode) */
void QuadzillaUIPageATVRiderSelect::OnMenuRefresh_00271ed0(u64 self) { }
/* 002727f0 (6200B) OnMenu (main key-dispatch: dpad/lb/rb/select/back across
     ATV+gear tabs with lock-checks (FUN-002f6d70/002f7760 + +0x5c8/0x598-0x5b0
     lock-tables), preview-updates (FUN-002760e0/00276380/00277440/002774d0),
     sfx (FUN-00255180), page-fades) */
void QuadzillaUIPageATVRiderSelect::OnMenu_002727f0(u64 self) { }
/* 002740c0 (852B) RiderPreviewRefresh-a (walk rider rows; vptr+0x88/0x8c shows;
     labels via FUN-00189bf0) */
void QuadzillaUIPageATVRiderSelect::RiderPreviewA_002740c0(u64 self) { }
/* 00274420 (852B) RiderPreviewRefresh-b (mirror of 002740c0 for slot-2) */
void QuadzillaUIPageATVRiderSelect::RiderPreviewB_00274420(u64 self) { }
/* 00274780 (1156B) GearRowsRefresh-a (gear-row cycle + labels; FUN-002f7760
     walk + lock-checks) */
void QuadzillaUIPageATVRiderSelect::GearRowsA_00274780(u64 self) { }
/* 00274c10 (1164B) GearRowsRefresh-b (mirror for ATV rows; FUN-002f6d70 walk) */
void QuadzillaUIPageATVRiderSelect::GearRowsB_00274c10(u64 self) { }
/* 002750a0 (160B) AcceptSlot-a (FUN-00275630 gear-check: fail -> FUN-00255180
     (cfg+0x2ac, 6, 0) deny + page+0x3e0 = 0; else: FUN-002760e0 (1, 0, 0)
     preview + vptr+0xa0 (param-4) + f+0x9e4 [param-2] = 0 + page+0x3e0 = 1;
     return ok) */
u32 QuadzillaUIPageATVRiderSelect::AcceptSlotA_002750a0(u64 self, int p2, u64 p3, u64 p4) { }
/* 00275140 (160B) AcceptSlot-b (mirror: FUN-002760e0 (2, 0, 0) + vptr+0xa8) */
u32 QuadzillaUIPageATVRiderSelect::AcceptSlotB_00275140(u64 self, int p2, u64 p3, u64 p4) { }
/* 002751e0 (132B) RefreshHeader (FUN-1039d0 (0x433ff0 %d,%d, f+0x7a8/0x7ac);
     widget-6-10 label; widget-5-10 label = f+0x79c) */
void QuadzillaUIPageATVRiderSelect::RefreshHeader_002751e0(u64 self) { }
/* 00275270 (304B) ModeRefresh (per-profile-0x1a0c mode widget-show/hide rows) */
void QuadzillaUIPageATVRiderSelect::ModeRefresh_00275270(u64 self) { }
/* 002753a0 (516B) OnSelRefresh (walk slots + vptr-anim (accept-highlight)) */
void QuadzillaUIPageATVRiderSelect::OnSelRefresh_002753a0(u64 self) { }
/* 002755b0 (8B) SelTo0xf (FUN-00233ae0 (self, p2, 0xf)) */
void QuadzillaUIPageATVRiderSelect::SelTo0f_002755b0(u64 self, u64 p2) { }
/* 002755c0 (48B) SelTo5 (FUN-00233ae0 (self, p2, 5); FUN-00277150 preview-anim) */
void QuadzillaUIPageATVRiderSelect::SelTo5_002755c0(u64 self, u64 p2) { }
/* 002755f0 (8B) SelTo0xe (FUN-00233ae0 (self, p2, 0xe)) */
void QuadzillaUIPageATVRiderSelect::SelTo0e_002755f0(u64 self, u64 p2) { }
/* 00275600 (48B) SelTo6 (FUN-00233ae0 (self, p2, 6); FUN-00277150 preview-anim) */
void QuadzillaUIPageATVRiderSelect::SelTo6_00275600(u64 self, u64 p2) { }
/* 00275630 (388B) Gear1Check (walk gear-store slot-1 sel (FUN-002f7760) vs
     +0x598-lock table; return ok) */
long QuadzillaUIPageATVRiderSelect::Gear1Check_00275630(u64 self, u64 p2, u64 p3) { }
/* 002757c0 (632B) PreviewRowsInit (walk rows: FUN-1039d0 label-init + vptr-anim
     per player-mode) */
void QuadzillaUIPageATVRiderSelect::PreviewRowsInit_002757c0(u64 self, u64 p2, u64 p3) { }
/* 00275a40 (216B) FetchTexPair (gear-store +0x1cc count + mesh-table fetch (cfg
     +0x408398-table +0x1c); gear-idx by slot-1 sel: +0x60 or +0x5c; f+0x7b4 =
     tex-by (+0x14-short * 0x10 + cfg-0x4083a0-table + 0x1c + 4); f+0x7b0 =
     tex vptr+0x30) */
void QuadzillaUIPageATVRiderSelect::FetchTexPair_00275a40(int self, int p2) { }
/* 00275b20 (232B) ReleaseTexPair (if f+0x7b0 and f+0x7b4: FUN-0036c968 copy-back
     (vptr+0x48 fetches); tex vptr+0x4c (0) x2 + vptr+0x10; f+0x7b0/0x7b4 = 0) */
void QuadzillaUIPageATVRiderSelect::ReleaseTexPair(u64 self) { }
/* 00275c10 (152B) GearTexPrep (FUN-002f7820 (gear-store); slot-3 or by profile+
     0x1a08: p2 * 9 + 2 -arg) */
void QuadzillaUIPageATVRiderSelect::GearTexPrep_00275c10(u64 self, u64 p2) { }
/* 00275cb0 (560B) GearApply (gear-select commit: FUN-002f7760 sel + lock-check
     + FUN-00233ce0 + labels + preview-refresh) */
void QuadzillaUIPageATVRiderSelect::GearApply_00275cb0(u64 self) { }
/* 00275ee0 (372B) ATVCheck (ATV-store sel (FUN-002f6d70) vs +0x5c8-lock; return
     ok) */
long QuadzillaUIPageATVRiderSelect::ATVCheck_00275ee0(u64 self, u64 p2) { }
/* 00276060 (128B) OnTick-lite (preview-rotate tick) */
void QuadzillaUIPageATVRiderSelect::TickLite_00276060(u64 self) { }
/* 002760e0 (672B) PreviewSet (arg-2 slot-id + p3/p4 args: per-mode preview-model
     config (vptr+0x88/0x8c/0x84 anim + labels)) */
void QuadzillaUIPageATVRiderSelect::PreviewSet_002760e0(u64 self, int p2, u64 p3, u64 p4) { }
/* 00276380 (544B) PreviewSet2 (mirror config for gear-preview slots) */
void QuadzillaUIPageATVRiderSelect::PreviewSet2_00276380(u64 self, int p2, u64 p3, u64 p4) { }
/* 002765a0 (976B) OnAcceptCommit (final commit: gear+ATV states -> profile-save
     path + FUN-0021ff20-style + vptr+0xc4 fwd) */
void QuadzillaUIPageATVRiderSelect::OnAcceptCommit_002765a0(u64 self) { }
/* 00276970 (912B) OnFadeRefresh (per-slot fade/anim + label refresh) */
void QuadzillaUIPageATVRiderSelect::OnFadeRefresh_00276970(u64 self) { }

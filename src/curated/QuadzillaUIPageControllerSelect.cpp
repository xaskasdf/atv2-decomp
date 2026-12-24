/* QuadzillaUIPageControllerSelect - 11 funcs (controller-select page + tex-hub)
 * globals: DAT_00404818 (cfg: +4 main-obj (+0x10 arr per-controller), +0x2ac
 *     sfx, +0x55c profile (0x1a0f sel-controller, +0x544 event-screen (+0x6c3-6c
 *     5, +0x620/0x624 sel-table, +0x6a1 sync, +0x654 +0x694 mode, +0x544-64c)));
 *     page: +0x130 tex-path (stride 0x104 x4), +0x264 player-obj, +0x248 widget,
 *     +0x3e0 dirty, +0x560 mode, +0x564 submode, +0x568 widget-idx, +0x56c dirty2
 *     , +0x570-0x5a8 tex-name (stride 0x104), +0x568 (same), +0x980-0x98c tex-ids (4
 * tables: 0x434660 (page-id), 0x434678 (ext), 0x434680/0x434690 (%d-names),
 *     0x433dd0/0x406cf0 (tex-path)
 * helpers: FUN-0025be60/0025c090/0025c510/0025c1a0/0025d700 (QuadzillaUIPage),
 *     FUN-00234130/00234110/00234210/00234270/002344e0/002314b0/002313e0 (widget
 *     -hub), FUN-00233ae0/00233ca0/00233f60/00233f00/00233e00 (mode-slots), FUN_
 *     00287150/00287210/00287260/002872b0 (page-args), FUN-00189bf0, FUN-00255180
 *     FUN-002646e0, FUN-0021ef90 (settings-sel-check), FUN-002f75c0/002f7630
 *     FUN-00151e10, FUN-0036fa00/0036f6b0/0036cb20 (strings), PSXTexMap_internal_
 *     001599090, FUN-001039d0, FUN-00103e70 free
 * vtable: 0x45c110
 */

/* 002865c0 (84B) ctor (FUN-0025be60 base; vtable 0x45c110 at obj+8; obj+0x560-
     0x568 = -1; obj +0x980-0x98c = 0) */
QuadzillaUIPageControllerSelect::QuadzillaUIPageControllerSelect() { }
/* 00286620 (172B) dtor (vtable 0x45c110; walk 4-tex-ids (+0x980-0x98c) child
     vptr+0x10; FUN-0025c090 base; free-arg) */
long QuadzillaUIPageControllerSelect::~QuadzillaUIPageControllerSelect(short free) { }
/* 002866d0 (420B) OnSwitch+texs (QuadzillaUIPages_internal_0025c1a0; FUN-0025d
     700 (0x434660); walk 4-tex: obj f+0x570-name-copy + ext-strip/. (FUN-0036
     fb98/0036cb20 + FUN-0036f788/0036fa00 (0x434678)); FUN-1039d0 (0x104, 0x43
     3dd0, 0x406cf0) -> PSXTexMap_internal_0015990 (0x22b8) -> obj+0x980-0x98c
     ar-args; if slot > 3 break: vptr+0x8c (show-mode by profile +0x1a0f walktex
     -obj, FUN-00151e10 (0x414, 3)) hub-tex-arg) */
QuadzillaUIPageControllerSelect::OnSwitchTexs_002866d0(u64 self) { }
/* 00286880 (744B) OnOpen (FUN-0025d430; page+0x560 = event-screen +0x620-byte-sel
     (FUN-002344e0/page+0x55c +0x1a0f*4); page+0x564 = 1; FUN-00233f60 (7-10),
     FUN-00233f00 (+0x568 = +0x1a0f + 7); if event-screen +0x654 +0x1a0f (page
     +0x560-not-empty): FUN-00233ca0 (3, 2) else (3, 1); FUN-00233e00 (0);
     FUN-00233ce0 (1, 1, page+0x1a0f); FUN-00234110 (page+0x1a0f) + FUN_00233ca0
     (page+0x568, uVar3); FUN-00287150 (page+0x560, page+0x564); FUN-1039d0
     (0x434680, 0x1a0f + 1) label-widget-0xa; widget-0xb/0xc vptr+0x18/0x8c/
     0x84 anim-refresh; page+0x56c = 0; if main-availability == 0: vptr+0xec
     (100, 2, 0, player-obj); FUN-1039d0 (0x434690, 0x1a0f + 1) label-widget (FUN
     -00234270 (page+0x248, 1, 2))) */
QuadzillaUIPageControllerSelect::OnOpen_00286880(u64 self) { }
/* 00286b70 (1504B) OnMenu (p2 == page+0x1a0f (sel-controller) and idle; player-id
     = f+0x264-param-2-arg+4; by-key: 0x23 (dpad-down): if not-page+0x248-slot:
     FUN-002314b0 (0); per-mode-3: page+0x56c = 1; 2: FUN-00287260 (0)
     + FUN-00287150; 1: FUN-00287210 (0) + FUN-00287150 + page+0x56c = 1; page+
     0x3e0 = 1; key-0x24 (dpad-up): FUN-002313e0 mirror-mode; 0x25/0x26 (lb/rb):
     mode-3/2: vptr+0xa4/0x9c (param-2) + FUN-00233ae0 or 1: FUN-00233ae0
     (param-2); FUN-00234110 (page+0x1a0f-arg) + FUN-00233ca0 (page+0x568);
     page+0x3e0 = 1; key-0x29 (back): vptr+0xc8 (1) + page+0x3e0 = 1 + widget-8
     vptr+0x94 (0, 0, param-2, param-3); key-0x2a (select): if page+0x56c and not
     -page+0x248-slot: FUN-002872b0 (param-2, page+0x560) config-save; if p2==0
     : event-screen 0x6c5-check: if set: +0x694 = +0x620; +0x6a1 = +0x654;
     page+0x438/0x43c = +0x6c3/0x6c4; FUN-00234110; vptr+0xec (7, 2, 0, arg3, 1);
     FUN_002646e0; page+0x3e0 = 1; else: vptr+0xc8 (1) + page+0x3e0 = 1; widget-
     0xb vptr+0x94 anim-refresh; then widget-0x428-idx-mode: 7: vptr+0xc8 (1); 
     0x89/0x8c/1/0x88: vptr+0xf0 (0, page+0x42c, 1) + FUN-00233ae0 (0, sfx-id);
     FUN-00255180 (cfg+0x2ac, 2, 0); page+0x3e0 = 0; FUN-0025c510 base) */
void QuadzillaUIPageControllerSelect::OnMenu(u64 self, ulong p2, u64 p3) { }
/* 00287150 (180B) RefreshSubmode (FUN-00233ca0 (1, p2); if not-FUN-00234110 (
     page+0x1a0f) == 1: FUN-002344e0 + FUN-002311d0 (0); FUN-00233f60 (4-6);
     FUN-00233f00 (p3 + 3); FUN-00233ca0 (p3 + 3, p2)) */
void QuadzillaUIPageControllerSelect::RefreshSubmode_00287150(u64 self, u64 p2, int p3) { }
/* 00287210 (80B) WrapMode (arg-2 == 0: page+0x560-- (wrap < 1 -> 4) else ++ 
     (wrap > 4 -> 1)) */
void QuadzillaUIPageControllerSelect::WrapMode_00287210(int self, long p2) { }
/* 00287260 (80B) WrapSubmode (arg-2 == 0: page+0x564-- (wrap < 1 -> 3) else ++
     (wrap > 3 -> 1)) */
void QuadzillaUIPageControllerSelect::WrapSubmode_00287260(int self, long p2) { }
/* 002872b0 (236B) ApplyConfig (event-screen +0x620-table [page+0x1a0f] = p3;
     event-screen +0x694 = p3; by sub-walk (FUN-00234130 (3)): mode-2: event-
     screen +0x654 +0x6a1 = 0 (walker-arg); mode-1: event-screen +0x654 +0x6a1 =
     1; FUN-0021ef90 (page+0x55c, p2, p3) push-settings) */
void QuadzillaUIPageControllerSelect::ApplyConfig_002872b0(u64 self, u64 p2, u64 p3) { }
/* 002873a0 (112B) OnSelAnim (arg-3 == page+0x1a0f and page+0x428 == 100: vptr+
     0xf0 (param-3, page+0x42c, 1); FUN-00233ae0 (param-3, sfx-id)) */
void QuadzillaUIPageControllerSelect::OnSelAnim_002873a0(u64 self, u64 p2, ulong p3) { }
/* 00287410 (188B) OnFadeInit (arg-3 == page+0x1a0f and page+0x428 == 0: player-id
     (**+0x264-tab < 0 -> 1); vptr+0xec (100, 2, param-3, playerId, 1);
     FUN-1039d0 (0x40, 0x434690, page+0x1a0f + 1) + widget-2 (FUN-00234270 (page+
     0x248, 1, 2)) label) */
void QuadzillaUIPageControllerSelect::OnFadeInit_00287410(u64 self, u64 p2, ulong p3) { }

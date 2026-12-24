/* Nac_Nac - 16 funcs (UI-manager state machine + profile-stat loaders)
 * globals: DAT_00404818 (+0x2b0 trick-obj)
 * mem-tags: 0x439658/0x4398c0/0x4398c8 (stat-keys), 0x439? (parser tables)
 * fields: f+8 vptr, +0x14c mgr-obj (+0x238 sub), +0x154 widget-list (+0x16c count
 *     ), +0x170 flag, +0x17c/0x180/0x184/0x188 (state/gate/seq/sub), +0x18c done,
 *     +0x1a0 scene-ref, +0x2a4 vec, +0x3cc stream, +0x700 (0x2bc) extra
 * helpers: QuadzillaScene_internal_0020aa10 (scene-spawn), FUN-00105fa0 (add),
 *     FUN-00230a60 (widget-fetch), FUN-001064b0 (base), FUN-00256a20 (trick-anim
 *     -release), FUN-00141810/00142150 (per-item-parse), FUN-00371398/00369558/
 *     00369570/003b5538 (str-split/parse)
 */

/* 002d2810 (176B) Respawn (if f+0x1a0 scene: QuadzillaScene_internal_0020aa10
     (spawn, f+0x2a4, 1) + add (-1); walk f+0x16c widgets (FUN-00230a60): if child
     +0x1c == 0: add to f+700 (0x2bc); add (f+700)); return 1) */
u32 Nac_Nac::Respawn(u64 self) { }
/* 002d28c0 (868B) StateTick (state-machine f+0x184 (11 states) gated by f+0x180:
     1: vptr+0x7c (f+0x17c) + mgr vptr+0x74 + vptr+0x84 (state, 0, 0, 0) + state
     = 4/sub 1 + mgr vptr+0x7c + sub+0x238-obj vptr+0x1c; 2: vptr+0x84 + state 4/
     sub 1 + same; 3: mgr vptr+0x80 poll: if sub == 2 -> state 9; sub = 0;
     4: poll: sub 1 -> sub+0x238 vptr+0x24 + state 0; sub 2 -> state 1; 5: poll:
     sub 2 -> state 10; 6/7/8: state 3/4/5 + sub 2 + mgr vptr+0x7c + sub-anim;
     9: FUN-00256a20 (trick-obj, 3) + state 0 + f+0x170 = 1 + f+0x18c = 0;
     10: FUN-00256a20 (trick-obj, 5) + f+0x18c = 1 + f+0x170 = 1;
     else: state 2 + f+0x180 = 0; if f+0x170: vptr+0x80; FUN-001064b0 base) */
void Nac_Nac::StateTick(u32 self, u64 p2) { }
/* 002d2c60 (220B) LoadVec3 (FUN-00141810 (f+0x3cc, arg-3); FUN-00142150 (arg-4,
     0x439658-table, 0x80); split by 0x4398c0/0x4398c8 seps -> 3 floats via FUN-
     00369558/003b5538 -> param-2[0..2]; return ok) */
u32 Nac_Nac_LoadVec3_002d2c60(int self, u32 *p2, u64 p3, u64 p4) { }
/* 002d2d40 (224B) LoadRGB (FUN-00141810; FUN-00142150 (arg-4/arg-5 key); split
     3 ints via FUN-00369570 -> param-2 = r << 0x10 | g << 8 | b; return ok) */
u32 Nac_Nac_LoadRGB_002d2d40(int self, u32 *p2, u64 p3, u64 p4, u64 p5) { }
/* 002d2e20 (396B) LoadMode-a (arg-8 == 0 branch: stream-parse + apply) */
u32 Nac_Nac_LoadA_002d2e20(int self, u8 *p2, int p3, u64 p4, u64 p5, u64 p6, u64 p7, int p8) { }
/* 002d2fd0 (60B) aux-small */
u32 Nac_Nac_AuxSmall_002d2fd0(u64 self) { }
/* 002d32e0 (236B) aux-load-b */
u32 Nac_Nac_LoadB_002d32e0(u64 self) { }
/* 002d35a0 (976B) aux-load-c */
u32 Nac_Nac_LoadC_002d35a0(u64 self) { }
/* 002d3970 (96B) aux-a */
u32 Nac_Nac_AuxA_002d3970(u64 self) { }
/* 002d39d0 (32B) aux-b */
u32 Nac_Nac_AuxB_002d39d0(u64 self) { }
/* 002d39f0 (136B) aux-c */
u32 Nac_Nac_AuxC_002d39f0(u64 self) { }
/* 002d2640 (464B) QuadzillaUIManagers_internal_002d2640 ctor-a */
u64 QuadzillaUIManagers_internal_002d2640(u64 self) { }
/* 002d3010 (216B) QuadzillaUIManagers_internal_002d3010 ctor-b */
u64 QuadzillaUIManagers_internal_002d3010(u64 self) { }
/* 002d30f0 (492B) QuadzillaUIManagers_internal_002d30f0 ctor-c */
u64 QuadzillaUIManagers_internal_002d30f0(u64 self) { }
/* 002d33d0 (456B) QuadzillaUIManagers_internal_002d33d0 ctor-d */
u64 QuadzillaUIManagers_internal_002d33d0(u64 self) { }
/* 002d3a80 (5192B) QuadzillaUIManagers_internal_002d3a80 MegaRefresh (giant
     per-manager refresh/state-dispatch) */
u64 QuadzillaUIManagers_internal_002d3a80(u64 self) { }

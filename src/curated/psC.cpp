/* psC - 47 funcs (media-player grid + layout + trick-tex walkers)
 * fields: f+0x68 player-arr, +0x170 count, +0x17c stride, +0x188/0x18c args,
 *     +0x194/0x19c/0x1a0/0x1a4 cfg, +0x2b3710+ tail = UIWidgets trick-tex family
 * helpers: FUN-001cca60 (track-len), FUN-00189e00/00189cc0/00189e70/00189cf0
 *     (media-cmds), FUN-00235050 (focus base), FUN-00369570/003b5538 (parse)
 */

/* 00237380 (44B) aux-a */
u32 psC_AuxA_00237380(u64 self) { }
/* 002373b0 (100B) aux-b */
u32 psC_AuxB_002373b0(u64 self) { }
/* 00237420 (200B) SetPlayers (f+0x188/0x18c = arg-2/3; walk f+0x170 players: FUN_
     00189e00 (cmd per-player with track-len * f+0x17c offset)) */
void psC_SetPlayers_00237420(int self, u64 p2, int p3) { }
/* 00237520 (256B) ShowPlayers (FUN-00235050 base; f+0x19c gate: FUN-00189cc0/
     00189e70 per-player; then FUN-00189cf0 config walk) */
void psC_ShowPlayers_00237520(int self) { }
/* 00237620 (320B) aux-c */
u32 psC_AuxC_00237620(int self) { }
/* 00237760 (88B) aux-d */
u32 psC_AuxD_00237760(u64 self) { }
/* 002377c0 (200B) aux-e */
u32 psC_AuxE_002377c0(u64 self) { }
/* 00237890 (144B) aux-f */
u32 psC_AuxF_00237890(u64 self) { }
/* 00237920 (116B) aux-g */
u32 psC_AuxG_00237920(u64 self) { }
/* 002379a0 (136B) aux-h */
u32 psC_AuxH_002379a0(u64 self) { }
/* 00237a30 (156B) aux-i */
u32 psC_AuxI_00237a30(u64 self) { }
/* 00237ad0 (96B) aux-j */
u32 psC_AuxJ_00237ad0(u64 self) { }
/* 00237da0 (56B) aux-k */
u32 psC_AuxK_00237da0(u64 self) { }
/* 00237de0 (60B) aux-l */
u32 psC_AuxL_00237de0(u64 self) { }
/* 00237e20 (140B) aux-m */
u32 psC_AuxM_00237e20(u64 self) { }
/* 00237eb0 (44B) aux-n */
u32 psC_AuxN_00237eb0(u64 self) { }
/* 00237ee0 (80B) aux-o */
u32 psC_AuxO_00237ee0(u64 self) { }
/* 00237f30 (80B) aux-p */
u32 psC_AuxP_00237f30(u64 self) { }
/* 00237f80 (80B) aux-q */
u32 psC_AuxQ_00237f80(u64 self) { }
/* 00237fd0 (116B) aux-r */
u32 psC_AuxR_00237fd0(u64 self) { }
/* 00238050 (96B) aux-s */
u32 psC_AuxS_00238050(u64 self) { }
/* 002380b0 (460B) aux-t */
u32 psC_AuxT_002380b0(u64 self) { }
/* 00238280 (564B) aux-u */
u32 psC_AuxU_00238280(u64 self) { }
/* 002384c0 (276B) aux-v */
u32 psC_AuxV_002384c0(u64 self) { }
/* 002385e0 (52B) aux-w */
u32 psC_AuxW_002385e0(u64 self) { }
/* 00238620 (aux-x) */
u32 psC_AuxX_00238620(u64 self) { }
/* 00238660 (aux-y) */
u32 psC_AuxY_00238660(u64 self) { }
/* 002386b0 (aux-z) */
u32 psC_AuxZ_002386b0(u64 self) { }
/* 00238710 (aux-aa) */
u32 psC_AuxAA_00238710(u64 self) { }
/* == trick-tex walkers (UIWidgets family tail) == */
/* 002b3710 (aux-ab) */
u32 psC_TexA_002b3710(u64 self) { }
/* 002b37f0 (aux-ac) */
u32 psC_TexB_002b37f0(u64 self) { }
/* 002b3930 (aux-ad) */
u32 psC_TexC_002b3930(u64 self) { }
/* 002b3970 (aux-ae) */
u32 psC_TexD_002b3970(u64 self) { }
/* 002b39d0 (aux-af) */
u32 psC_TexE_002b39d0(u64 self) { }
/* 002b3a90 (aux-ag) */
u32 psC_TexF_002b3a90(u64 self) { }
/* 002b3b30 (aux-ah) */
u32 psC_TexG_002b3b30(u64 self) { }
/* 002b3ce0 (aux-ai) */
u32 psC_TexH_002b3ce0(u64 self) { }
/* 002b3e40 (aux-aj) */
u32 psC_TexI_002b3e40(u64 self) { }
/* 002b3fb0 (aux-ak) */
u32 psC_TexJ_002b3fb0(u64 self) { }
/* 002b3ff0 (aux-al) */
u32 psC_TexK_002b3ff0(u64 self) { }
/* 002b4050 (aux-am) */
u32 psC_TexL_002b4050(u64 self) { }
/* 002b4060 (aux-an) */
u32 psC_TexM_002b4060(u64 self) { }
/* 002b42a0 (aux-ao) */
u32 psC_TexN_002b42a0(u64 self) { }
/* 002b4390 (aux-ap) */
u32 psC_TexO_002b4390(u64 self) { }
/* 002b4480 (aux-aq) */
u32 psC_TexP_002b4480(u64 self) { }
/* 002b44b0 (aux-ar) */
u32 psC_TexQ_002b44b0(u64 self) { }
/* 00237b30 (aux-as) */
u32 psC_AuxAS_00237b30(u64 self) { }

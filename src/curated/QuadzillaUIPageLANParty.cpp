/* QuadzillaUIPageLANParty - 22 funcs (LAN lobby: net-scan list + join)
 * globals: DAT_00404818 (cfg: +0x298 event-screen +0x7d8, +0x2d0 gear-obj);
 *     profile (+0x55c) LAN-tables: +0x67b (stride 9 name), +0x6a8 (stride 4 id),
 *     +0x6bc char, +0x6c8/0x6cc/0x6d0/0x6f8 (stride 0x40 entry slots)
 * page: +0x560 text-ring obj, +0x564 mac-list container, +0x568 cursor, +0x5b0,
 *     +0x5b4 net-state (0/1/2/3/5/6), +0x5b8 dirty, +0x5c0 hash, +0x5c4 join-list,
 *     +0x2c78-0x2c80 state, +0x248 widget, +0x428 pages, +0x550 idle
 * tables: 0x435530 (page-id), 0x435540/0x435548/0x435550 (open-labels), 0x435468/
 *     0x435478/0x435490/0x4354a0/0x4354b0/0x435520 (state-labels), 0x4355??,
 *     0x433a88 (empty-str), 0x30a3c0 (MAC-neg)
 * helpers: FUN-0025be60/0025c090/0025c510/0025c1a0/0025d700/0025d430 (p), FUN_
 *     00234210/00234130/00234110 (widget-fetch), FUN-00189bf0 (set-label), FUN-
 *     002ac510/002ac4b0/002ac550/002ac340/002ac600/002ac6f0/002ac2b0 (LAN-list),
 *     FUN-0021e070/0021e1e0 (profile-LAN-sync), FUN-002185e0 (row-fetch), FUN_
 *     002a2760 (row-pos), FUN-002f76e0 (gear-name), FUN-00318870 (mac-copy),
 *     FUN-003190a0 (net-connect), FUN-0036fa00/0036f8b8/0036cb20 (strings),
 *     FUN-00105fa0, LineBreaker_internal_00344960, FUN-001039d0/00103e30/
 *     00103f20/00103e70 (alloc/free), FUN-003ac9f8/003ae500 (MAC-fetch)
 * vtable: 0x459da0
 */

/* 002a81e0 (76B) ClearJoinList (while count f+0x5c4: FUN-002ac510 fetch, free,
     FUN-002ac4b0 remove) */
void QuadzillaUIPageLANParty_ClearList_002a81e0(int self) { }
/* 002a8230 (136B) PurgeNetEntries (walk f+0x5c4: entry = FUN-002ac510;
     if FUN-002a82c0 (sync) fails: keep, i++; else FUN-002ac4b0 remove + free) */
void QuadzillaUIPageLANParty_PurgeNet_002a8230(u64 self) { }
/* 002a82c0 (140B) SyncEntry (FUN-0021e070 (profile, entry+8, +0xc); if 0: fail;
     else FUN-0036fa00 (profile-entry+0x34, entry+0x14 name); entry+0xc = +0x20;
     profile+0x18 = entry+0x28; if set: FUN-0021e1e0 (profile); ok) */
u32 QuadzillaUIPageLANParty_SyncEntry_002a82c0(int self, int entry) { }
/* 002a8480 (204B) SyncPlayerRows (walk 3 slots (stride 0x40): if profile+0x6c8
     >= 0: name-idx = +0x6cc; FUN-1039d0 (profile+0x67b + idx*9, 9, +0x6f8 name);
     profile+0x6a8 [idx] = profile+0x6d0; FUN-002f76e0 (gear-name) -> +0x6bc) */
void QuadzillaUIPageLANParty_SyncPlayerRows_002a8480(int self) { }
/* 002a8550 (60B) NetConnect (FUN-002ac340 (f+0x564 mac-list); FUN-003190a0
     (uRam004b7e78 connect); page+0x5b8 = 1) */
void QuadzillaUIPageLANParty_NetConnect_002a8550(int self) { }
/* 002a8590 (104B) SendMacAddr (FUN-00318870 (mac-buf, arg-2); uVar1 = FUN-
     002ac6f0 (f+0x564, mac-buf); page+0x5b8 = uVar1) */
void QuadzillaUIPageLANParty_SendMacAddr_002a8590(int self, u32 *p2) { }
/* 002a8600 (528B) ProcessNetPacket (if page+0x5b4 == 3 (join-sent): FUN-002ac2b0
     (hash, f+0x564, page+0x5c0); FUN-0036f8b8 (hash-vs-packet arg-2): if !=:
     state 5 (fail) or 6 (packet+0x10 empty) else 5 (ok); else (scan-mode): walk
     f+0x564 entries: hash-match (FUN-0036f8b8): if new: copy packet (8-u32 name
     + +0x10/0x14 + 0x20-name2 + +0x58) into entry; entry+0x168 = 1; FUN-002ac600
     (f+0x564, entry, i); page+0x5b8 = 1) */
void QuadzillaUIPageLANParty_ProcessNetPacket_002a8600(int self, u8 *pkt) { }
/* 002a8810 (1644B) SetNetState (arg-2: state-2 (join-ok): widget-0xd/0xe/0xf/
     0x10/0x11/0x12/0x13/0x14 shows (vptr+0x84/0x80/0x8c/0x88); widget-0x12 label
     = 0x4354b0; state-1 (scanning): widget-0xd-0xe shows, 0xf/0x10/0x13/0x14
     vptr+0x84/0x8c; widget-0x11 label = 0x4354a0, 0x12 = 0x4354b0; state-0
     (idle): widget-0xd-0x11 shows; labels: 0x11 = 0x435468, 0x12 = 0x435478,
     0x13 = 0x435520, 0x14 = 0x435490) */
void QuadzillaUIPageLANParty_SetNetState_002a8810(u64 self, char state) { }
/* 002a9090 (256B) ReleaseList (walk rows f+0x8 (f+0x0 arr): child vptr+8 (child,
     1) free; FUN-00103f20 (f+0x0); while mac-list f+0x20 count > 0: pop-last
     (FUN-002185e0 + free + FUN-002ac550); if mac-list: FUN-00103f20 (f+0x8) +
     free-mac-obj; free-arg) */
long QuadzillaUIPageLANParty_ReleaseList_002a9090(long self, short free) { }
/* 002a9190 (132B) RingRefresh (arg-2 new-cursor: f+0x18 = arg-2; walk f+0x8
     rows: FUN-002a2760 (f+0xc + i * f+0x4 pitch, rows[(f+0x18 + i) % f+0x8]))
     */
void QuadzillaUIPageLANParty_RingRefresh_002a9190(int *ring, int p2) { }
/* 002a9220 (352B) SetList (arg-2: pop-all rows; if arg: LineBreaker_internal_
     00344960 (arg-2, rows, f+0x14 width, f+0x24 wrap); f+0x1c = 0; fill visible
     rows (vptr+0x1c (row, str)) up to f+0x8 count / f+0x8 slots; rest = 0x433a88
     empty) */
void QuadzillaUIPageLANParty_SetList_002a9220(int *ring, long p2) { }
/* 002a9380 (140B) ScrollUp (if f+0x1c > 0: RingRefresh ((f+0x18-1+f+0x8) % f+0x8
     ); f+0x1c--; top-row label = rows[f+0x0 [f+0x18]]) */
void QuadzillaUIPageLANParty_ScrollUp_002a9380(u64 self) { }
/* 002a9410 (192B) ScrollDown (if f+0x1c + f+0x8 < rows-count: RingRefresh ((f+
     0x18 + 1) % f+0x8); f+0x1c++; bottom-row label = rows[f+0x1c + f+0x8 - 1])
     */
void QuadzillaUIPageLANParty_ScrollDown_002a9410(u64 self) { }
/* 002a94d0 (40B) GetSelIdx (return max(1, *mac-count - f+0x8 + 1)) */
int QuadzillaUIPageLANParty_GetSelIdx_002a94d0(int self) { }
/* 002a9500 (136B) HideRows (if row-count > 0: walk f+0x8 rows: child vptr+0x14)
     */
u32 QuadzillaUIPageLANParty_HideRows_002a9500(int *self) { }
/* 002a9600 (112B) dtor (vtable 0x459da0; ReleaseList (f+0x560, 1); FUN-0025c090
     base; free-arg) */
long QuadzillaUIPageLANParty::~QuadzillaUIPageLANParty(short free) { }
/* 002a9670 (68B) OnSwitch (QuadzillaUIPages_internal_0025c1a0; FUN-0025d700
     (0x435530); page+900 = 0; page+0x2c80 = 0) */
u64 QuadzillaUIPageLANParty::OnSwitch(u64 self) { }
/* 002a96c0 (528B) OnOpen (FUN-0025d430 refresh; widget-0x10 label = 0x435540
     (FUN-00189bf0 + vptr+0x80/0x88); widget-0x12 label = 0x435548 + vptr+0x80/
     0x88; widget-0x13/0x14 vptr+0x80/0x88/0x8c; widget-0xa: f+0x94/0x98 = f+
     0x7c/0x80; f+0xd8/0x78 = 0; f+0xd4 = 0; f+0xe4 = 0; f+0x38 = 1; vptr+0x80;
     page+0x564 state = 0; page+0x2c78/0x2c7c = 0, +0x2c80 = 1; FUN-0036cb20
     (mac-buf 0x2c) + FUN-1039d0 (0x15, 0x435550) + FUN-003ac9f8 (mac2) +
     FUN-003ae500 (mac-buf, 0x30a3c0) local-mac-init) */
void QuadzillaUIPageLANParty::OnOpen(u64 self) { }
/* 002a98d0 (1048B) OnMenu (gated by event-screen +0x7d8 and page+0x428 != 0x24;
     FUN-00234130 base; p2==0 idle: key-0x26 (scroll down): if page+0x2c80 state
     2/4: FUN-002a9410 (f+0x560 ring) ...; key-0x25 (scroll up mirrored 002a938
     0); plus net-state machine keys) */
void QuadzillaUIPageLANParty::OnMenu(u64 self, long p2, long p3) { }
/* 002a8350 QuadzillaUIPages_internal_002a8350 (shared OnOpen-list-builder) */
void QuadzillaUIPages_internal_002a8350(u64 self) { }
/* 002a8e80 QuadzillaUIPages_internal_002a8e80 (shared tick/net-poll) */
void QuadzillaUIPages_internal_002a8e80(u64 self) { }
/* 002a9590 QuadzillaUIPages_internal_002a9590 (shared ctor/alloc ring) */
void QuadzillaUIPages_internal_002a9590(u64 self) { }

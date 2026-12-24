/* Batch2: mini-modulos curados (los ya leidos en pasada-2) */

/* ==== QuadzillaMenuItem_PositionOverlaySelector == 4 funcs ==== */
u64 PosOverlaySel_ctor_002c7b60(u64 self) { /* vtable-0x45da90 + base-002c5880 */ }
long PosOverlaySel_dtor_002c7ba0(long self, short freeFlag) { /* dtor */ }
/* 002c7c00 (144B) INPUT (key-4): field-0x104-de-parent-arg = 1
   + DAT-0x29c->0xc0->0xe0-vtable-0x78-call (args self-0x34-self->0x88)
   + 002c5a40-2 */
u32 PosOverlaySel_input_002c7c00(u64 self, long p2, u64 p3) { return p2 == 4; }
u64 PosOverlaySel_ctorB_002c7c90(u64 self) { /* vtable 0x45da70 */ }

/* ==== QuadzillaMenuItem_QuitToChampionshipMenuPrompt == 3 funcs ==== */
u64 QuitChampMenu_ctor_002c6df0(u64 self) { /* vtable-0x45db30 */ }
long QuitChampMenu_dtor_002c6e30(long self, short freeFlag) { /* dtor */ }
/* 002c6e90 (180B) INPUT (key-4): si-parent-0x34->0x34 != 0: element-vtable-0x7c
   + field-0x20 |= 0x1c (bits!) + parent-vtable-0x78-call (fieldito-0x34-arg,
     self-0xfffffffff-arg) + 002c5a40-2 */
u32 QuitChampMenu_input_002c6e90(u64 self, long p2, u64 p3) { return p2 == 4; }

/* ==== QuadzillaMenuItem_QuitToMainMenuPrompt == 3 funcs ==== */
u64 QuitMainMenu_ctor_002c6c80(u64 self) { /* vtable-0x45db50 */ }
long QuitMainMenu_dtor_002c6cc0(long self, short freeFlag) { /* dtor */ }
/* 002c6d20 (208B) INPUT (key-4): si-parent-0x38 != 0: element-vtable-0x7c-call
   + FUN-002be370 (parent-arg-5) + (si-DAT-0x298-0x36d != 0: FUN-002be3c0-arg-1) +
   parent-0x38-vtable-0x78-call (args self-0x34 + self->0x88) + 002c5a40-2. */
u32 QuitMainMenu_input_002c6d20(u64 self, long p2, u64 p3) { return p2 == 4; }

/* ==== QuadzillaGhostMenu == 3 funcs (vtable 0x45dc50) ==== */
u64 GhostMenu_ctor_002c5e50(QuadzillaGhostMenu *self) { /* base + field-0x48 = 0 */ }
long GhostMenu_dtor_002c5e90(QuadzillaGhostMenu *self, short freeFlag) { /* dtor */ }
/* 002c5ef0 (236B) INPUT (key-4): si-parent-0x34->0x34-args-checks (0x274-fieldito!):
   FUN-002ef600 (release-lut); (si-parent-vtable-0x84-de-cascade-args! */
u32 GhostMenu_input_002c5ef0(u64 self, long p2, u64 p3) { /* input */ }

/* ==== QuadzillaMenuItem_ContinueChampionshipEvent == 3 funcs ==== */
u64 ContChampEvt_ctor_002c66b0(u64 self) { /* vtable-0x45dbb0 */ }
long ContChampEvt_dtor_002c66f0(long self, short freeFlag) { /* dtor */ }
/* 002c6750 (244B) INPUT (key-4): parent-DAT-0x29c-vtable-0x1a0-call + parent-vtable-
   0x7c + (if-0x36d == 0: vtable-0x128 (args 0); else: field-0x17c = 7
     (continue-champ-idx!) + vtable-0x128 (args 0)); 002c5a40-2. */
u32 ContChampEvt_input_002c6750(u64 self, long p2, u64 p3) { return p2 == 4; }

/* ==== QuadzillaMenuItem_MusicTrackChange == 3 funcs (vtable 0x45dbf0) ==== */
u64 MusicTrackChange_ctor_002c6290(u64 self) { /* ctor */ }
long MusicTrackChange_dtor_002c62d0(long self, short freeFlag) { /* dtor */ }
/* 002c6330 (252B) INPUT (key-4): FUN-002be370 (parent-0xc0->0xf8-args:
   if-0x36d == 0: fieldo-6-arg else-5 + FUN-002be3c0 (arg-0-clear);
   per-center-3-args-fieldito-vtable-0x78-call (args self-0x34-self->0x88);
   002c5a40-2. */
u32 MusicTrackChange_input_002c6330(u64 self, long p2, u64 p3) { return p2 == 4; }

/* ==== QuadzillaMenuItem_ChangeATVRider == 3 funcs (vtable 0x45db90) ==== */
u64 ChangeATVRider_ctor_002c6850(u64 self) { /* field-0x48 = 6 + 0x4c = 0 */ }
long ChangeATVRider_dtor_002c6890(long self, short freeFlag) { /* dtor */ }
/* 002c68f0 (240B) INPUT (key-4): (si-DAT-0x298-0x36d-0x4c-de-args-0x36e:
   FUN-00322440 (fam-pack-args-0x544-0x8-0x1890-args); byte-0x36d = 0;
   parent-0x34-vtable-0x7c + field-0x17c arg-fieldito = field-0x48! */
u32 ChangeATVRider_input_002c68f0(u64 self, long p2, u64 p3) { return p2 == 4; }

/* ==== AmbientSound == 3 funcs (vtable 0x456bd0) ==== */
int AmbientSound_ctor_00205310(AmbientSound *self) { /* fields 0x30/0x34 = 0 */ }
long AmbientSound_dtor_00205350(AmbientSound *self, short freeFlag) { /* dtor */ }
/* 002053d0 (280B) ELEMENTS-CREATE: FUN-00103ee0 (alloc (count * 0xc-args
   + 0x10, tag 0xef3) + FUN-0034d200 (0x205160-args-0-c-stride-count) = field-0x34;
   per-0x30-sprintf-read-FUN-00141810-args (field-0x34-arg-0xc-«-args-+vtable-8-pos! */
u32 AmbientSound_create_002053d0(int self, u64 param_2) { /* create */ }

/* ==== TextureMapManager == 4 funcs ==== */
int TxtMapMgr_ctor_0016b610(TextureMapManager *self, long p2) {
  /* base-001c7880 + vtable-0x453030 + fields-0xa8-0xc0 (8-fields) + reg-arg-2 */ }
long TxtMapMgr_dtor_0016b6c0(long self, short freeFlag) { /* vtable-0x4530a0-base */ }
long TxtMapMgr_dtorFull_0016b720(TextureMapManager *self, short freeFlag) {
  /* vtable-0x453030 + vtable-release-0x7c + FUN-00182cc0-pool + base + free */ }
u64 TrackObj_ctor_0016b7f0(Track *self) { /* vtable-0x4530d0 fields-0x30-0x40 = 0 */ }

/* ==== QuadzillaUIPageProfileView_AmSx == 4 funcs (vtable 0x45aec0) ==== */
int PageProfileViewAmSx_ctor_00298e10(int self) { /* FUN-0025d700 (arg 0x434dd8) */ }
long PageProfileViewAmSx_dtor_00298e60(long self, short freeFlag) { /* dtor */ }
void PageProfileViewAmSx_tick_00298ec0(u64 self) {
  /* FUN-002f59f0 (DAT-0x2c8-arg-7) + QuadzillaUIPages_internal_002960d0 */ }
/* 00298f00 (316B) INPUT: keys 0x23/0x24-cascade-checks (byte-0x17d-2-args-1:
   FUN-00293bb0 (0x29-0x1f / 0x27-0x1d) + field 0x3e0 = 1 + 00296e60-base. */
void PageProfileViewAmSx_input_00298f00(u64 self, long p2, long p3) { /* input */ }

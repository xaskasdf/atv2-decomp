/* ContainerList.cpp — curation stub (157 funcs, 8278 gen lines) */
#include "types.h"

/* ===== CL1: ContainerList-dup-family (0x2eb540..0x2efc70) =====
   basic ContainerList helpers con memtablas 0x43ba40/0x43c2d0/0x43c390/0x43c7d0:
   - init-124B ×5 (002eb540/2eb750/2efc70/2f51f0/2f9e10): alloc cap*4;
   - grow-152B ×7 (002eb870/2eb910/2eb9b0/2eba50/2f53d0/2fa030);
   - setters de mini-data-cursor 002eb510/2eb720 (48B zero-5int1bit);
   - getters de 20B: 002eb4f0/2eb6c0/2eb850;
   - add-with-grow: 002eb5c0/2eb7d0;
   - remove‑by-value: 002eb640; clear: 002eb6e0; get: 002eb850. */
u32 ContainerList_init_002eb540(int list, int cap, u32 tag) {}
u32 ContainerList_grow_002eb870(int list, int newCap) {}
u64 ContainerList_zero_002eb510(u64 list) {}
u32 ContainerList_add_002eb5c0(u64 list, u32 val) {}
u32 ContainerList_removeVal_002eb640(int *list, int val) {}
u32 ContainerList_get_002eb6c0(int list, int idx) {}
void ContainerList_clear_002eb6e0(int *list) {}

/* ===== CL2: gfx dma / vif-commands (0x1565f0..0x157c80) ===== */
/* 001565f0 (208B) DMAC-CHANNEL-START: REG_DMAC_STAT/PCR set con bit-de-idx;
     if ≤9 → dispatch-void *(&PTR_LAB_0041f920)[channel] (func-ptr table!);
     RESET-DONE-per cuando ≥. */
u64 DmaChan_start_001565f0(ulong channel) {}

/* 00156760 (1304B) VU2/DMA-SYNC (param_1 = timeout-ms, param_2 = mask):
     bit0: D1-VIF-STAT-wait (con RCNT0-timer-measure! 0xe100-per-overflow * 
     0.0017361111-ms (240,000mhz-frame-clock), timeout 0x3e9-ms);
     bit1: GIF-STAT-0xfc0-wait (même timeout);
     luego: si-ok y (iRam00489038 != 0) && (0x88fb0 + frame*30 < 0x89038->0x50):
         *(0xc4) = 0 (clear-flag);
     else: FUN_0034fb00/FUN_00350b30/FUN_0034f880 + FUN_00161790(scene) +
       *(0xc4) = uVar6-flag + iRam00488fb0 = current-frame-count;
     return lVar5 (status-code 1-3). */
long DmaSync_00156760(long timeoutMs, ulong mask) {}

/* 00156c80 (292B) PSXRT-ctor (vtable 0x452c70 tree-node):
     FUN_001640d0 + FUN_00158880 (0x78-buffer-init) + FUN_001274d0 (0x90-init);
     fields 0x54 = 2, 0x58 = 1 (mode!), 0x5c/0x60 = 0, 0x64 = 0; fields 0x68-0x70..
     0x8c/0x74/0xd4 = 0; bit0 de 0xd8-set;
     0x40 = 0; 0x44 = 0; 0x48 = 50.0f, 0x4c = 300.0f (dump-fps defaults!);
     0xc0-0xc4 = 0; REG_GIF_MODE = 4 (PACKED!); */
int PSXRT_ctor_00156c80(ContainerList *self) {}

/* 001570d0 (152B) DOUBLE-BUFFER-SETUP (FUN_0034fad8 x 3):
     fields 0xcc/0xd0/0xc8-release-buffer-handles (per page 0/1/2):
       byte-0x40-set (bit-clear de 0xbf) = "buffer-start-flag". */
void Dbuf_setup_001570d0(int self) {}

/* 00157170 (124B) CLEAR-CONFIG (param_2 = buffer-offset, param_3 = mode-bits):
     reset-fields 0x30-0x3c; if param_3 == 0 y field 0x2c != 0: mode = 2 (or 1-bit); 
     FUN_0015ee60 (0, uRam0048a1e0, param_2-or-0, field 0x28, mode); */
u32 Dbuf_clearCfg_00157170(int self, long p2, ulong p3) {}

/* 001571f0 (100B) FIELD-VALIDATE (cur-arg): 
   if (param_3 == 0): mode = (* 0x2c-field != 0) | 2 (bit-check);  = !0 */
u32 Field_validate_001571f0(u64 self) {}

/* 00157260 (320B) PAUSE-CONTINUE (main-frame-tick):
     (cGp-0x461124-fresh-check!): uRam-0x488fc8 = -1;
     si iRam00499038 != 0: FUN-001bac30 (crouch-tick);
     si iRam00489030 == 0: (parent-0x50->vtable-0x24) (iRam-0x489038, 0)
       (pause-mode); else: cRam-0x461128-fresh-check (+0x88fd0 = -1) +
       parent-0x50-vtable-0x24 (1) + 0x28 (continue!);
     (mastr-0x8a1e0->vtable-0x3c-0x28-tick); uRam-0x88fb8/fc0 = 0;
     (field 0x488f9-0x488fa0-copy-fields via FUN_001459e0);
     FUN_00157b70 (vsync-wait!): si == 1: parent-0x50-vtable-0x24 (self). */
u32 Pause_tick_00157260(u64 self) {}

/* 001573a0 (48B) RECREAUX-harness (some-void-with-fun 0x001573d0). */
void RndHarness_001573a0(void) {}

/* 001573d0 (288B) DMA-SENTRIX-FUN (set of 4-args): param_3/param_4-vec-float
     parse (iStack-10-0x280 / 0x1c0-default), + FUN-0015f4b0 (uRam-0x48a1e0, vec,
     param_3, arg-4, param-6/7/8, param-9). */
u32 DmaParse_001573d0(u64 p1, long p2, int p3, long p4, u64..p9) {}

/* 00157510 (248B) DMA-WRITE (channel 0-VIF0 / 1-VIF1 / 2-GIF):
     si param_4 != 0: FlushCache(0);
     ch 2 (GIF): FUN-00156760 + REG-DMAC-2-GIF TADR/QWC-0/CHCR-0x105;
     ch 1 (VIF1): FUN-00156760 + REG-DMAC-1-VIF1 TADR/QWC-0/CHCR-0x1c5;
     ch 0 (VIF0): wait REG-DMAC-0-VIF0-CHCR-0x100-clear + set-TADR/QWC/CHCR-0x1c5. */
void DmaKick_00157510(u64 self, long ch, long addr, long p4) {}

/* 00157610 (212B) double-buf-write (4-words push: arg-2 de size-0x10):
   per-Double-buffer-0 (0x60-0xc8-field-count) or 1 (0x6c-0x70):
     check-cap 0x2000; copy-u32x4; push-entry; iRam-0x88fb8-conint-incr. */
int Dbuf_push_00157610(int self, u32 *p2) {}

/* 001576f0 (16B) copy-16-bytes (FUN-0036c968). */
void Dbuf_cpy16_001576f0(u64 p2, u64 p3) {}

/* 00157700 (180B) push-N-entries (param_3 = count-of-0x10-bufs). */
int Dbuf_pushN_00157700(int self, u32 *p2, int count) {}

/* 001577c0 (176B) push-with-save-arg-2-to-field-0x74 (record-last-ptr!). */
int Dbuf_pushSave_001577c0(int self, u32 *p2) {}

/* 00157870 (88B) push-with-dup-check (si field 0x74 == param_2: return 0);
     si DAT-0x294 < 3: FUN-001577c0(self, 0x3bab00); else FUN-001577c0-with-args. */
u64 Dbuf_pushDupChk_00157870(int self, int p2) {}

/* 001578d0 (48B) buffer-swap (arg param_2 = page-idx):
     ch1: field-0x64-count = 0; field-0x60-pointer = field-0x5c (reset-page!);
     ch2: field-0x70-count = 0; field-0x6c-pointer = field-0x68. */
void Dbuf_flip_001578d0(int self, int p2) {}

/* 00157900 (348B) FLIP-BUFFER-STAGE:
     si bit0 de 0xd8-active:
       si param_2 != 0: parent-0x50-vtable-0x28 (tengo "flush-cmd");
       checks: (field-0x54 == 1 && field-0x70 > 0) || (field-0x54 == 2 &&
         field-0x64 > 0) && (DAT->0x294 > 0 == 1 (wait-vsync!)) &&
         (FUN-00157b70 (vsync-wait) == 1));
       si-both-buffers-oké: FUN-001578d0 (reset-page!) + field-0x58 = field-0x54;
         (si-field-0x54 == 1: uVar1 = 2 else: 1); field 0x54 = uVar1 (swap!);
         si-DAT->0x294 > 1: FUN-00178850 + FUN-00178890; (uRam-0x48a1c0);
         FUN-00157a60 (flip-kick!); FUN-00178860 (uRam-0x48a1c0, field-0x58);
       return 1; else-return 0; */
u32 Dbuf_flipStage_00157900(u64 self, long p2) {}

/* 00157a60 (272B) FLIP-KICK (arg-param_2 = page):
     if bit0 de 0xd8-active:
       page 1: si-field-0x64 > 0: field 0x8c = 0; iRam-0x88fc0 += field-0x64;
         *(u16 *)0x60-buf = (0x0, 0x0, 0x70-bank-0x32-args) = dma-chain-header;
         FlushCache(0) + FUN-00157510 (D1-vif1-tadr-sel 0x5c, 0, 0);
       page 2 (else): si-field-0x70 > 0: analogo con field-0x68. */
void Dbuf_flipKick_00157a60(u64 self, int p2) {}

/* 00157b70 (80B) VSYNC-WAIT: cGp-0x488fe0-fresh-check (init-0xffffffff);
     FUN-00156760 (0, 3) == 0 (vsync-DMA)-return 1. */
u32 Vsync_wait_00157b70(void) {}

/* 00157bd0 (68B) flush-page (vtable-0x28 + bit-clear de 0xd8). */
void DbufFlush_00157bd0(int self) {}

/* 00157c80 (1384B) DRAW-FRAME-PACK (screen-snapshot): args de DMA-kicker:
     copy-fields (0x1f0/0x1f8/0x1fc/0x200/0x204-field: pkl-y-varios!);
     if-field-1-inst: Batches-of-children (iStack-8/4, 0x32c/0x328-field-checks)
       fields-0x338/0x33c = (u32)param_2-2/3 de float-formats-of-args;
     setup-dma-chain (via DmaRenderItem-0x00127b30/0x00127800/0x00127960/0x001279e0):
       DMA-0x11000000-STYLE + 0x3000000 + 0x2000000 + (0x112-last-0x4-grid) de 0x800/0xc-era;
     setup-size-packets: 0x18/0x40/0x19/0x41-GIF-style (4-pkgs-de DMA-ranges):
       (auStack-20-0/1-pkgs_with uStack-30-0xeeeeeeee-DMA-DRAM-mask);
     si-param_5 != 0: (param-5-check!): (0x47)-style-package-set (glm-mix: '0x02'
       -73−-0nen-to-support-the-DMA-0x47-ARG32-tag and-much more).
     end-of-fun: 001279e0-close + 0x14000000-close; */
u32 DmaFramePack_00157c80(int *self, int *p2, u64 p3, long p4, long p5) {}

/* ===== CL3: Container-list-helper-family (del-todo-el-mod-aural) =====
   add-early-family-0x264ba0..0x264da0 (5-func):
   - 00264ba0 (68B) mini-ctor-sub (0025be60-base; vtable-0x45d030; caps:
       fields-0x560/0x564 = 0. (0x3e4 = 1 (init-flag!). */
u64 PageCaps_ctor_00264ba0(ContainerList *self) {}

/* 00264bf0 (96B) dtor: vtable-0x45d030; base-0025c090; free. */
long PageCaps_dtor_00264bf0(ContainerList *self, short freeFlag) {}

/* 00264c50 (72B) CREATE: base-0025c1a0 + FUN-0025d700 (vtable-0x433990!) +
     FUN-00151e10 (add-to-0x414-list, idx-0) */
u64 PageCaps_create_00264c50(u64 self) {}

/* 00264ca0 (64B) PERITEM-DEFP: si-parent-0x234-0x184 == 5: FUN-001d3e20
     (DAT-0x2b0->0xb4, 500, 0) = "track-sel-sound"; */
void PageCaps_deinitSound_00264ca0(int self) {}

/* 00264ce0 (180B) TICK:
     fields 0x560 = 0, 0x564 = 1; FUN-0025d430-base-tick;
     (parent-vtable-0x18-0x48-chains): si != 0 y char (0x55c->0x1a14 != 0):
       FUN-00339100 (0x540-tag) ~ p2-chain; FUN-vtable-0xec-call (args 0xc, 2, 0, 1, 1)
       + FUN-00264da0 (field 0x430 = 2);
       (0x55c-frame-0x1a14 = 0 (clear-flag!)); */
void TrackSelect_tick_00264ce0(u64 self) {}

/* 00264da0 (16B) set-fields-0x430/0x434 = 2 (doble-mode-trigger!). */
void TrackSelect_mode2_00264da0(int self) {}

/* 00265080 (1408B) MENU-STATE-MACHINE (feeling-para (audio lbl "NameEntry!")):
     field-0x560 += dt; si > 30.0 && field-0x428 == 0:
       vtable-0xc4-call (0x3b, 1, 1) (idle-0xc-load!); field-0x560 = 0;
     si field-0x1a14 (DAT-0x55c) != 0 && 0x428 == 0:
       FUN-00339100 → FUN-vtable-0xec + 00264da0;
     si field 0x430 == 2 && field-0x434 == 0: (LOAD-MODE!):
       FUN-0021c540 (parent-tag-0x438) + FUN-0021c660 + FUN-0021c370 (config-load);
       per-8-elements: FUN_00234270 (setup-parent) + vtable-0x8c-call;
       si-load-OK: vtable-0xec-call (args 0x8a, 4, 0, field-0x42c, 1);
         field-0x430 = 0; return FUN-0025c750 (base-tick);
       sino: per-slot-fun (args 7 slot-idx):
         slot 1: (vtable 0x8c, 0x4339c0-sprintf-name);
         slot 3: sprintf 0x4339e0; slot 4: sprintf (0x431e60 + name);
         slot 6: 0x433a10; slot 7: 0x433a40;
       FUN-002f6cf0 (track-config-set! (DAT-0x2cc, 0, 0x693-field-char));
       per-7-elems: FUN-002f76a0 (port-sel-item-args (DAT-0x2d0, 0, idx,
         *(0x544 + idx + 0x68c)));
       bVar1 = *(0x544 + 0x13); while-loops-FUN-002f7850/0x7820 (toggles-check!);
       fields 0x6c3/0x6c4/0x6c5 de ptr (0x544)-offset-0xd8/0xdc-maps:
         (self-0x438->0x6c3 = field; self-0x43c->0x6c4 = field; 0x6c5 = 1-ready!);
       per-8-elements-de-0x248-list (001ffelset 00234210-plenum):
         slot 8/9: vtable-0x80; slot a/c/e/f/10: vtable-0x84; slot b/d/11: vtable-0x8c;
       field-0x430 = 0 (done!); */
void TrackSelect_stateMachine_00265080(float dt, u64 self) {}

/* ===== CL4: SOUND-OBJECTS (0x2cf700-0x2cf8c0) ===== */
/* 002cf700 (128B) SND-ATTRIBUTE-OBJ (vtable 0x45e4d0 base-00158580):
     fields: 0-0x2c (add-fields) + 0x14/0x18/1c = int-fields + (+0x38-pkgs);
     0x38/0x3c/0x40/0x44 = color-0x80808080-vpack; 0x48 = 0xff (alpha);
     0x50/54/58/5c = 0x80808080-decimals. */
u64 SndAttr_ctor_002cf700(u64 self) {}

/* 002cf790 (56B) SET-REGBIT (field (param_2 * 4 + 0x38)): format-arg-to-arg-6:
     0x38 = param-5 | (p4 (b8==buff-f0000000): 
     (p4-0xff << 8 | p6 << 0x18 | p3-0x8-0xff << 0x10-p XXXX); */
void SndAttr_setbit_002cf790(int p1, int p2, u32 p3, u32 p4, u32 p5, int p6) {}

/* 002cf7d0 (12B) SET-VEC0x14/0x18 (fields (param_2/param_3-ints). */
void SndAttr_setVec_002cf7d0(int self, u32 p2, u32 p3) {}

/* 002cf7e0 (12B) SET-SUB-VEC (fields 0x1c-0x20: both = param_1! */
void SndAttr_setSubVec_002cf7e0(u32 p1, int p2) {}

/* 002cf7f0 (12B) SET-VEC-0xc/0x10 (args int-field-2). */
void SndAttr_setMainVec_002cf7f0(int self, u32 p2, u32 p3) {}

/* 002cf800 (100B) SET-ALPHA-BYTE (0x48-bit-arg-param_2-0x8-bit):
     0x38/0x3c/0x40/0x44 (4-bits-alpha_pkgs). */
void SndAttr_setAlpha_002cf800(int self, byte alpha) {}

/* 002cf870 (8B)/002cf880/002cf890/002cf8a0/002cf8b0 (8B) get-fields-0x34/0x14/
     0x18/0x1c/0x20. */
void SndAttr_setField34_002cf870(int self, u32 p2) {}
u32 SndAttr_get14_002cf880(int self) {}
u32 SndAttr_get18_002cf890(int self) {}
u32 SndAttr_get1c_002cf8a0(int self) {}
u32 SndAttr_get20_002cf8b0(int self) {}

/* 002cf8c0 (2300B) DRAW-SOUND-EFFECT-STATE (arg-param_2-per-step-vu0-cmd):
     - per el params-1 (field-4-family), field-0x18-parent-config-valids (0x4c-tag);
     - field-select-de-dma-style (0x1f0/-soup);
     - alpha-buf-init (0x48-field-per-ie);
     - DMA-chained-build (DmaRenderItem calls and pkgs):
       (DMA-0x11000000-STYLE + 0x3000000 + 0x2000000 + de DMA-0x800/0xc-pkgs + 
       0x0/3f + 0x11e + per-of-0x24/0x2c-0x28/0x30-field + (0x3f-0xff-coll-pkg!);
       luego-vtable-call-FUN-001279e0-close + 0x14000000-close;
     if param_2 != 0: iFlushCache(0); */
void DrawSoundEffect_002cf8c0(int self, int param_2) {}

/* ===== CL5: page-Player-entries (0x2d0210..0x2d0f20) ===== */
/* 002d0210 (132B) find-player-lut: si param_4 != 0: per-0x88-count-of-parent
     (parent-0x29c->0x40-0x34-list): si-field-0x7c == field-0x17c->0x30-match:
       call-FUN-002d0d70 (load-position-de-per-param_2-idx); return. */
void PlayerLut_find_002d0210(int self, u64 p2, u64 p3, long p4) {}

/* 002d02a0 (20B) mini-list-zero (3-ints). */
u64 MiniList_zero_002d02a0(u64 list) {}

/* 002d02c0 (68B) dtor: self + free (if 0 < param_2). */
long MiniList_dtor_002d02c0(long self, short freeFlag) {}

/* 002d0310 (252B) TRACK-SELECT-FIELDS-ctor (vtable-0x45e4e0):
     base-0020f370 + vtable-0x45e554 (sub-vtable-0x38-field);
     FUN-00151d60 (0x1e0-list-init) + FUN-002d1630 (0x204-vtable-init);
     fields-1c0-0x220 = 0 (10-fields);
     ContainerList_init (0x1e0, 0x10) + 002d1660 (0x204, 0x10);
     fields-1f8/200/21c = 0. */
int TrackTbl_ctor_002d0310(ContainerList *self) {}

/* 002d0410 (84B) Track-dtor (si +8: free + self). */
long TrackTbl_dtor_002d0410(long self, short freeFlag) {}

/* 002d0a20 (848B) PAUSE-TRACK-SELECT-audio:
     si-0x1d4 == 0 && field 0x1f4-visible-0x0531 != 0 (de 0x500):

         per-0x4-of-parent-0xc0-element-0x88-item: FUN-002e9510 (search-0x40a00000
         + args-player-0x88) + FUN-002e9650 (0x439500); field-0x1f4-visible =
         1; FUN-002d10d0 (start-tick);
     if-field-0x1d8 == 0 (no-timer-done + field-0x500):
       field-0x1f4-check: (si-field-0x220-float == 0.0: field 0x220 =
         0x40c00000 (6.0-seconds!);
         per-4-players: si-0x290-item != 0: vtable-0x2c-8-call (0-clear);
         si-0x88-item != 0: FUN-002e9510 (args 0xbf800000, idx 0xf);
         if-iStack_4 < parent-0x40-0x88-count: item-0x30-1-field-bit-set 0x40000);
       else: 0x220-remaining -= dt; per-4-players (0x290-item-vtable-0x2c-8-call
         (0) clear);
       si <= 0.0: 0x220 = 0; iStack-4-of-FUN-0036e7a0-rand-base-field-0x1fc-count:
         while-FUN-00151e90 (list-0x1e0-0x4-try-lookup) == 0: idx-wrap ++ count;
       FUN-002d1280 (start-tick-with-index!);
       per-0x4-of-parent-0xc0-0x88-item: FUN-002e96b0 (idx, 0xf) + per-4 
       ir-play-call (bit-clear de 0x40000-field).
     FUN-00211490-base-tick! */
void TrackPause_audioTick_002d0a20(float dt, u64 self) {}

/* 002d0d70 (432B) SELECT-TRACK-SETTINGS-CHECK (per-param_2 (player) + param_3
     (track-idx)):
     si field-0x218 == 1 (READY!):
       field-*(0x1c0) += 1 (COUNT!); field-0x1d4--; field-0x1d8--;
       element-0x21c-vtable-0x1c-call (0);
       per-0x200-list-of-parent-0x1dc-slot:
         FUN-002d17c0 (track-info): si field-0x1c-idx == param_3-match:
           FUN-002d1760 (remove-idx); break;
       si 0x1d4 < 0: field-0x1d4 = 0;
       FUN-002d0f20 (re-sort!);
       per-4-of-parent-0xc0-fields (0x1c4-list: element-vtable-0x2c-8-call (0)
         re-init; y-0xa8-item: FUN-002e7590 (set-idx)!);
       item (0x1b4-field): vtable-0x2c-8-call (0). */
void TrackPause_select_002d0d70(u64 self, int p2, int p3) {}

/* 002d0f20 (432B) TRACKS-RESORT-CHECK (0x1f8-field-family: sort-por-0x1c0-field):
     iRam copy-de-4-players-per-count + FUN-0036dd98 (copy-table-field-bits) +
     per-0x4-of-parent-0x40-0x34-fields (0x30->0x28-idx = rank)!
     per-of-4-of-parent-(0xc0-0x174-elem-vtable-0x2c-8-call (0-clear);
     field-0x1f8-parent-per-slot: FUN-0036dd98 (copy-table-bits) + (per-player 
       fields-0x28-mainten-callback!). */
void TrackTbl_resort_002d0f20(int self) {}

/* ===== CL6: mini-list-helpers (0x2eb490..0x2eb850) =====
   (igual que S1-per-family-de-StuntObjective: setters/getters/de-remove + mini:
    002eb490 = remove-at; 002eb4f0 = get; 002eb510 = zero; 002eb5c0 = add;
    002eb640 = remove-val; 002eb6c0 = get; 002eb6e0 = clear; 002eb720 = zero2;
    002eb7d0 = add; 002eb850 = get.) */
u32 MiniListRemove_at_002eb490(int *list, int idx) {}
u32 MiniListGet_002eb4f0(int list, int idx) {}
u64 MiniListZero_002eb510(u64 list) {}
u32 MiniListAdd_002eb5c0(u64 list, u32 val) {}
u32 MiniListRemoveVal_002eb640(int *list, int val) {}
u32 MiniListGetB_002eb6c0(int list, int idx) {}
void MiniListClear_002eb6e0(int *list) {}
u64 MiniListZeroB_002eb720(u64 list) {}
u32 MiniListAddB_002eb7d0(u64 list, u32 val) {}
u32 MiniListGetC_002eb850(int list, int idx) {}

/* 002ebb80 (188B) CHAR→UI-ID (contains-a-char-to-UI-tipo): 3/'b/B' = 3;
     'v/V' = 2; 'h/H' = 1; 'r/R' = 4; 'l/L' = 0; default 0. */
u32 TrackCharToUi_002ebb80(char c) {}

/* 002ebc40 (440B) STUNT-TRACK-PAGE ctor (vtable-0x45f310):
     base-00105b30; FUN-001a2400 (0x38-vtable-evt-list-init) + FUN-002efc40
     (0x21c-list-alloc-init 0x10) + FUN-002ec250 (reset-all-fields);
     fields-0xd8-0x118: 0 (10-caps);
     0x118/0x11c/0x120/0x124 = {0x140, 0xe0, 0x280, 0x1c0} (defaults!);
     0x130/0x134/0x13c = 0; 0x128 = 1; 300 = 1. */
int TrackPage_ctor_002ebc40(ContainerList *self) {}

/* 002ec250 (180B) TRACK-SETTINGS-RESET: field-0x34/0x138 = 0;
     per-4-0x4-stride-base: fields (0x164-0x2b0) = 0 (numerous);
     field-0x4c = 0, field-0xcc = 0, field-0x80-0x84 = 0, 0xc8 = 0;
     fields-0x214/0x218 = 0; FUN-002efcf0 (clear-0x21c-field). */
void TrackSettings_reset_002ec250(ContainerList *self) {}

/* ===== CL7: player state-settings state-machine (0x2ed5e0..0x2efa50) ===== */
/* 002ed5e0 (804B) PLAYER-ENTRY-PROCESS (per-param_2-buf):
     for-0x138-0x4-count-pages: sprintf-name + FUN-00141810 (parse-read):
     per-0x4-frames-inf (0x34-frame-fields-de-0xc-0x8-count):
       field-0x44-mode:
         3: (0x43bf88-string) + floats-parse: FUN-002e2b30 (x-y-pos-!);
         else: FUN-00141ca0 (read-0x43bfa0-bits-list):
           per-0xc-count: sprintf-idx + FUN-00141ca0 (auStack-4-byte);
             FUN-002ebb80 (char-to-ui) + y item-vtable-0x68-call (ui-mode);
         luego FUN-00142330 (0x43bf88-floats) + fun-vtable-0x74-call (args x, y).
     field-0x70-list: per-4-caps: FUN-002e88c0; */
void TrackPlayer_process_002ed5e0(int self, u64 buf) {}

/* 002ed910 (516B) SCORE-DISPLAY-MODE-CONFIG (per-0x138-list-args):
     per-matching entries-field-0x44 == 9:
       DAT->0x298->0x4: 0xb: use-0xa8-item: (si-0x40-0x88 == 1: vtable-0x18; else
         vtable-0x20); 
       0x2: (parent-0x30-0x1cc->0x30-state): si == 0: vtable-0x20;
         elif ∈ {1, 2}: (0x40-field == 1: vtable-0x18) + FUN-002e77f0 (set-state); */
void TrackPlayer_scoreDispCfg_002ed910(int self) {}

/* 002edb20 (72B) REFRESH-REFRESH-UI (si-DAT-0x270 == 0x26c-1: call-FUN-00106240). */
u64 TrackPlayer_refreshUI_002edb20(void) {}

/* 002edb70 (332B) OVERLAY-RENDER-MAIN (args):
     si field-0x114 != 0: iRam-0x489038->0x50-vtable-0x30-call (args self->0x118, 0);
     si field-0x13c != 0 (STATUS-active!):
       FUN-002ff360 (common-dma-start); FUN-001412c0 (alloc-buf);
       QuadzillaOverlayManager_internal_002ef040 (init-params);
       Parameterblocks_internal_00141630 (buf, self->0x2c0, 0);
       FUN-002ef790 (mode-lookup); QuadzillaOverlayManager_internal_002ed170
         (self, buf, mode); FUN-002edf00 (render-buf); FUN-002ed5e0 (parse);
         FUN-002ed910 (score-cfg); FUN-002efa50 (state-machine);
       si-field-0xe0 != 0: FUN-002c0250 (input-classify!);
       FUN-002eef70 (reset-children); field-0x13c = 0;
       (FUN-002ff570-close-DMA); FUN-00141310-free-buf.
     luego-FUN-001062e0 (base-REFRESH-UI si-DAT-0x270-check); return-1. */
u64 Overlay_renderMain_002edb70(u64 self) {}

/* 002edcc0 (356B) RENDER-CLEAR-CHECK (main):
     cGp-0x488fe0-fresh-init-check (init-0xa95e8-0xffffffff);
     si-DAT-0x26c < 2: FUN-00106370 + FUN-002ede30; 
     elif DAT-0x270 == (DAT-0x26c - 1): (DOUBLE-COMP-owner!):
       get-0x489038-fields (0x1f0-0x204-as-uStack);
        (defaults 0x280-0x1c0-elements);
       FUN-00158800 (0x130-arg-tad-clear) + FUN-00158740 (close);
       FUN-00106370 + FUN-002ede30;
       FUN-00158800 (field-0x134-swap-clear!) + FUN-00158740 (close);
     return 1. */
u32 Overlay_renderClear_002edcc0(u64 self) {}

/* 002ede30 (208B) PLAYER-HUE-SETUP:
     per-4-children (parent-0x2a0-idx-de-4-args):
       *piVar1 = parent-get (de-0x138-0x4-count): (si-parent-field 0x40-0x34-item
         -> 0x30-float <= 0.0: vtable-0x34-call (0xff1ed71e-dark-hue!);
         else: (0xffc83c3c) lighten-hue. */
void TrackPlayer_hueCfg_002ede30(int self) {}

/* 002eef60 (16B) BODY-ACTIVATE (set-fields-0x13c = 1, y 0x140 = param_2). */
void TrackBody_activate_002eef60(int self, u32 p2) {}

/* 002eef70 (196B) FREED-CHILDREN (childs-of-parent-0x138-table-walk:
   FUN-00105fa0-free-args-list-fine); */
void TrackBody_freeChildren_002eef70(u64 self) {}

/* 002ef170 (196B) table-pos-freed-family (per-parent-0x34-list-args): */
void TrackTbl_freePortable_002ef170(int self) {}

/* 002ef240 (268B) table-pos-render-all (per-field-0x44-mode-match + fun-of-
     table-0x38-args): (fun-of "Y" per-table-and-vtable-0x18-call + FUN-001eb930
     (add-to-parent-list!) */
void TrackTbl_processItems_002ef240(int self, int p2) {}

/* 002ef350 (296B) table-pos-next (per-vtable-0x20-call + vtable-0x50 (0-arg)
     per-bit-last-check!): */
void TrackTbl_processItemsNext_002ef350(int self, int p2) {}

/* 002ef480 (376B) STATE-STATE-TICK (arg-parent-0x34-list-de-bits):
     per-element-de-0x138-0x4-parent-and-0x8-count: si-field 0x4c-bit0 y field 0x29-
       bit0: fun-001a24b0 (add-into-parent-0x38-list!); vtable-0x18-call;
       uVar2 = 1;
     per-field-0x60-item-args (parent-0x298->0x10-count): si-bit0 de 0x31:
       fun-001a24b0 + vtable-0x168-0xa0-call (eluch-args!); uVar2 = 1;
     return uVar2. */
u32 TrackBody_stateTick_002ef480(int self) {}

/* 002ef600 (136B) TRACK-TEXTURE-MERGE (per-0x38-count-de-list): fun-vtable-0x20
     call (0-args) + vtable-0x50-call (0-args); luego FUN-001a2550 (clear-list!); */
void TrackBody_merge_002ef600(int self) {}

/* 002ef690 (96B) FULLSCREEN-MODE (vtable-0x144-lookup:
     arg-param_2 == -1: field 0x144-use;
     si field-0x144-lookup == 3: field 0x114 = 1 + iRam-0x489038->0x28 = 0 +
       field 0x118/11c/120/124 = {0x140, 0xe0, 0x280, 0x1c0} (fullscreen-yes!);
     else: field-0x114 = 0. */
void TrackBody_fullscreen_002ef690(int self, int p2) {}

/* 002ef790 (204B) MODE-LOOKUP (de DAT-0x298->0x4-field):
     case 0/1: 10; si-field-0x14 != 0: 9; caso-2: (0xc-field-check: 2/1/else
       3-args); else-fallthrough: 0xffffffff-fail; caso-3/4/5: 0; caso-6: 8;
     caso-7: 5; caso-8: 6; caso-9: 7; caso-10: 4; caso-0xb: 1. */
u32 TrackMode_lookup_002ef790(void) {}

/* 002ef870 (472B) ELEMENT-FREE-BY-CHILD (per-args-and-children):
     si field-0x80 != 0: parent->vtable-0x18-call;
     si field-0x84 != 0: FUN-002e5560 (tick-t);
     per-4-children (stride-0x4): si-field-0x88 != 0: FUN-001eb930-base +
       element->0x29-bit-clear (0xfb) + FUN-002e97f0 (style-tick);
       si-field-0x50 != 0: bit-clear-de-0x29; si-field-0x70 != 0: FUN-002e88c0;
       si-field-0x4c != 0: FUN-002e3080 (idx-arg-counter);
     per-0x30->0x40-0x88-args: (element->0x9ec/0x9f0-field: fun-table-check +
       add-to-parent-list!);
     FUN-002ef170 (free-portable). */
void TrackBody_freeChildrenB_002ef870(u64 self) {}

/* 002efa50 (256B) BODY-STATE-MACHINE (de-parent-fields):
     field-0x128 (parent-300 = 0!); per-4-0x174-list (check-0x10-count):
       then-MAIN-cascade (0x128 == 0-branches); continue-de-cascada; */
void TrackBody_stateMachine_002efa50(int self) {}

/* 002efb50 (28B) mini-fill (fields 1 = param_2-0xff-bit-check: field
     1 = param_2 & 0xff; field-2 = 0; field-0 = param_3; field-0x30-bit-clear. */
u64 TblFill_002efb50(u64 list, u32 p2, u32 p3) {}

/* 002efc40 (48B) list-zero (4-ints). */
u64 TrackList_zero_002efc40(u64 list) {}

/* 002efcf0 (56B) list-clear: memset-0x36cb20; */
void TrackList_clear_002efcf0(int *self) {}

/* 002efd30 (752B) STFUNTS-STATE-ALLOC (huge base-ctor!):
     FUN-002f51c0 (0x988c-list-zero); 0xdfc = -1; 0xdf0 = 0;; 0x370/74/78 = 100
       (limite defaults 0x00x-0x3c-0x37-c);
     0xdf4 = 1 (GAME-TAG!); 0xdf8 = 0; 0x78/0x7c/0x80 = 1;
     field-0x9c0/0x9c4/0x9c8/0x9cc = 0/-1/0/0;' 0x37c = 0; 0x84-byte = 0;
     field-0x98a8 = 0; ContainerList_init-0x988c (cap-0x10-t-0x10);
     per-2-stunt-pages-0x1e0-page-0x18-0x14-strides (de 0x18-elems: fields 0x1c-...
       -0x14 (field-0x1c = 0), (0x9d0-0x14-field-0x14-0x12), 0x9d0 = 0-void-array
       (0x1e0 * 0x18-0x14-0x30-0x14-stack-ico arrays - fields-0x38/3c/40-0x44:

           (0x1e0-field = 0x43340000 = 180.0-float); fields-0x34-0x38-0x3c
           (init-180.0-0); (0x9d0 = 0-idx-0x14);
     per-field-0x18-0x1e0-page-0x1c0/74-0x84-steps): fields-a30-clear-bit0-4 +
       0x1c-0x370-0x18a4-0x1884-etc: init-local-0x18-0x18a4-args;
     memsets: 0x9888-pool-0x4508 + 0x5380-0x4508.';
     0x50-0x28 + field-0-0x28 + field-0x28-0x28 (3-fam);
     field-0x9888-pool = self-0x9888 + 0xe40; 0x9888-user-ptr-pool-alloc: = 0;
     fields-0x98a0/0x98a4 = 0; 0-args-0; return-self; */
int StuntState_alloc_002efd30(int self) {}

/* 002f0020 (292B) STFUNTS-STATE-DTOR:
     si-field-0x9c0/0x9c8/0x9cc: FREE-args; 0x988c-list-cleanup (list-id-free);
     FUN-002f5090 (main-clear-of-0x98a0); vtable-0x10-call (parent-0x98a4);
     free (0x9894-field); free (si-0-args). */
long StuntState_dtor_002f0020(long self, short freeFlag) {}

/* 002f0150 (152B) DMA-CHAIN-WRITE (0x1c0-copy-of-param_3-α-len-param_4):
     memset-0x1c0-0x134 + FUN-0036c968 (memcpy arg-param_4-stride);
     FUN-0035d228 (uRam-0x48a1e0→0x50-field-arg send-0x20-arg (0x50;
       -0x300-0x20-check)); then field-0x300-check = ret. */
u32 StuntCmd_write_002f0150(int self, u64 p2, u64 p3, u64 p4) {}

/* 002f01f0 (336B) DMA-DOUBLE-BUF-PAGE-WRITE:
     uVar3 = (param_4 + 0xf) >> 4 (qwc-count);
     si-field-0x78 == 1: field-0x7c-count-alloc; FUN-0035d418 (wait-sync);
       FUN-0035d228 (buf-0xe40) + field-0x78 = 2 + 0x9888 = field-0x5380-page;
     elif field-0x78 == 2: field-0x80-count-alloc; field-0x78 = 1 +
       fun-0x9888-pool-pag (field-0x28-y-0x5380-0x28-alloc); */
u64 StuntCmd_writePaired_002f01f0(u64 self, u64 p2, u64 p3, int p4) {}

/* 002f0340 (48B) ALLOC-SLOT-ID: (field 0xdf0)++ (si < 0xc9-count!);
     else-return-0xffff (UNUSED); (set-field-0xdf0-idx + return;
    0x-un-used-return-0x76 =).  */
u16 StuntSlot_allocId_002f0340(int self) {}

/* 002f0370 (204B) SLOW-SEARCH-FREE (first-free-id-de 0x37c-count-fields):
     per-entry: si-0x9c0-idx == 0: si-iStack-4-is-0-x-y (el-first-minimum-score
     match + lo!): set-0x9c0-idx = 1 + 0x9c8-idx = 0 (alloc-registration!) */
u32 StuntSlot_findFree_002f0370(int self) {}

/* 002f0440 (208B) STFUNTS-LOOKUP-NAME-INDEX (param_2-by-name):
     de-0x298-field-0xdf8 == 0-check; sinon: de-0x98a4-of-0x1c-0x10-array-scan-
     fields-FUN-0036f6b8-strcmp: si == 0: return-idx; else-return -1; */
int StuntName_checkName_002f0440(int self, u64 param_2) {}

/* 002f0510 (48B) FREE-ID (param_2-idx-check): si-in-0x37c-range: 0x9c0-idx = 0 */
void StuntSlot_freeId_002f0510(int self, u32 p2) {}

/* 002f0540 (928B) ALLOC-STUNT (arg-param_2-idx-for-of-2-alloc: per (param_4 ==
     0 fwd-scan (0x0-0x1f, 0x1cc-0x18-0x1e0-page), params-0x340-bit-0-check-wait/
     2.5-float-field-a40-values: él-first-max-180-check; then-set-stunt-info:
       (si-bit0 de a30 == 0: field 0xa40 = 3.0f; else-0);
       o_bit_0-set-de-bits-0x-a30-0xBE-field-0x340-0x18-0x14-stride-mode 8 + 
       (web-linked-elante (p2-idx-stunt-id: (param_2-0x00-x <<-a30 (fields-0x340-
         (packed-idx = (24-bits: 0x-s0-lo-activebits))) + 0x-9d0-float-field--
       (el "stunt-page-0x24-0x9d0-0x14-count array-is-free" 0x-2-0x-0x-9d0-
       fields-0x0-0x-0x-6-0x-0x-0x-x1 (field-0x340-is-0x-0x-xx. */
u32 StuntAlloc_findSlot_002f0540(int self, u32 p2, u32 p3, int p4, byte p5) {}

/* 002f08e0 (1956B) stunts-DUAL-ALLOC (el-de 2-simul-relation: (params-0
      fwd + 1 (bwd-scan-from-0x-2-de-0x-0x-fwd-y-desc): Fun-0x-0x-bank-0x-0x-0x-0x-0x-0x-0x-
     regres-bits-0x-2x-0x-0x-0x. (Es el-ALLOC-de SLOW-OR-« ácsilo-full-i OS-OG-ENGE. */
u32 StuntAlloc_comboAlloc_002f08e0(int self, u32 p2, u32 p3, u32 p4, int p5, byte p6,
                                   u32 *p7, u32 *p8) {}

/* 002f1090 (140B) STUNT-FREE-BY-DESC (per-if-match: de-0x340-0x1c-stride-str */
void StuntFree_pack_002f1090(int self, u32 p2) {}

/* 002f1120 (12B) lens-RESET: FUN-00333c80 (0x43c2e0 =. */
void CameraLens_reset_002f1120(void) {}

/* 002f12d0 (8B) getter-field-0xdf4 (mode-tag). */
u32 StuntState_getMode_002f12d0(int self) {}

/* 002f12e0 (152B) elem-count-alloc (parent-0x1c0-for-cyc!): fun state '(298'
     "enqueue-slight-0x-0x-0x-0x-1100
   獨 a-   2x-0
    -8"

         (0.5-chunked  
void StuntCmd_enqueue_002f12e0(u64 self) {}

/* 002f1380 (192B) DMA-PAGE-RESET (si-field-0xdfc == -1: return 0):
     max-count-checks-field-0xe00-vs-0x9888-0x1c-field (max-of-2-pos!);
     uVar4 = 0x21 (0x20-si-field-0x78 == 1); FUN-002f01f0 (alloc-page!);
     field-0xdfc = -1; *(0x9888-pool-ptr-inner) = 0; memset-0x4508-args. */
u64 StuntCmd_pageReset_002f1380(u64 self) {}

/* 002f1820 (432B) STANTT-RESET-STATE (item-c-id-arg-de-0x-args):
     field-0xdf0 = 0; memsets (0x380-0x640 / 0x340-0x30 / 0x9d0-0x60);
     per-2-pages (0x1e0-stride): per-0x18-0x14-strides: (fields-0x-a30-¿clear-bits
       -0x-6-0x-la-args (0x-a34-a38-0xffffffff; -a3c-0x0-field; a40-per-0x-0x-0x-180.0f);
     per-0x37c-count-field de slots: fields-0x-0x9c0-0x-0x-0x-0x-0x-0x-0x-4-0-0x-0x-0x-0x-
       vals-0x-9c8-0x-0x-180.0f-x-args;
     (0x-0x9888-list elements 0x-fД-0x-args-fun-free!); class-clear-0x988c-list;
     FUN-002f0150 (write-DMA-arg-0x23, 0, 0). */
void StuntState_reset_002f1820(u64 self) {}

/* 002f19d0 (72B) name-lookup-via-idx-getter (field-0xdf8-check: + ret */
u32 StuntName_getIdx_002f19d0(int self, u64 p2, long p3) {}

/* 002f2720 (1812B) STANTS-LOG-FULL (the complete-stunts-registry!):
     - (param_10 < 0): FUN-002f0440-find-name-idx;
       si < 0: 0xffffff96 (STANT-UNFIND!);
     - FUN-002f0370 (alloc-slot-slow-scan): si == -1: 0xffffff95 (no-free);
     elif param-5 == 0 базес ψ;
     (param-5 != 0): sint-0x2x-0x-x-x-x-args-x-“-“-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«
     - else-dup-0x-0000000---(0x-0x-0x-0x-0x-0x-0-x-x-x-args)-0x-x-x-“-“-“-«-«
     áalos-FUN-0036fb98-log + 0036f6b8-.strip-of-"..."-last char, -FUN-0036f788
     + FUN-0036fa00. (name-set: 0x-arg-havel-2.
     fun name-de-PSXFileIO (0x33f510-0x43c360): si-not-fd: 0xffffff8e;
     fun.com presta-0x-0x0x34-0x-0x-0x-0x-x-x-...-0x-γ-...-«. 
     fun-copiar-item-0x9cc-list (per-5-0x2-funcarg-header
     -fun-ceil-of-0x-0x-0x-0x-0x-0x-0x-«-«-«-«-«-«-«-. 
     FUN-002f0540 (alloc-of-2-slot-of) (fun-potentially-0xffff-continue-00
     -0x-0x-«-«-«-«-«-«-«-0x-...-RIX-0x-0x0x-0x-«-0x_0;
     fun - Ferrán-FUN-002f1090-or-CREATE0x-0x-0x-args-with-0x-0x-0x-0x-«-obsi-
     fun - encontré-FUN-002f1090-y-FUN-002f0510-s (0xfunct-la-"-« IF-0x-0x
     ×0x-################################-0x-0x-76-“-“-“-“-“-“-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-(p2-of
         -«-“-“-“-«-«-«-«-«-«-«-«-«-«-«-«-«-«-“-“-«?-«-«-«-«-.-need-loop--param_8:
           si-param_8 < 0xb4: (arg-param_7 * 0x8-idx-<"x-«-somewhere-«-0-0x- ¡); 
           else: (argRedux-0x-76-“-«-0x-0x-fun-0x-«-«—)-(эн-(0x-“-«-«-«-...));
         else: 0x-0x-arg Redux-«-«-«-«-0x/error (0xfffffffff8f): FAIL;
         (if-field-0xdfc == 0x3f: FUN-002f1380-reso; 0xdfc++; pool-0x9888-fast- \\
             -añadir-rec-0x7 (0xဏes-…-«-«-«-«-«-«-«-«-«-«-… )
         (0x-«-«-«-«-«-«-«-«-field-rec-0x8 (0x-l (0x-args-«-«-«-«-«-«-«-«-«-«-
              (0x-c-fú-0x-0x-comb-0x-«-«-«-«-«-«-»-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«.
     (0x-0x-0x-0x-0x-0x-0x-0x-...-0x-«-«-0x-«-«-«-«-«-«-«--re-.
  8 предполагается (0x-«-«-«-«-"-«-«-«-«-«-«-«-«-«-“-«...
-0x-0x-0x-0x-0x-0x-0x-«-«-«-«-«-«-«-«-«-«-«-«-0x-(-x года».
``   *-0x-0x-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-« - 0x-«.
**/ †8 -xel-américa 0x-«-0x-0x-«-«-«-«-«-«-«-«-«-「-«-«-0x-0x
``=*/<<<
void StuntState_combo_002f2720(u64 self, u64 p2, u32* p3, u32 p4, long p5, u64 p6,
                               int p7, long p8, int p9, int p10) {}

/* 002f2e40 (344B) record-mini-event (with 2/0x-0x-0x-“-«-«-«-«-«;

     (params: si-param_3 (0--0x100:-invalid!.0: 0xffffff8c;
     fields: 0xc-ptr-uStack-10, 0x10-value-param_3, 0x14-value-param_4-or-1, 
     uStack-4-p5-idx; if-param_6 == 0: FUN-002f1380-check + (0xdfc)++ + 
     rec-type-2-write-pkg (campo 0x-0x9888-list (self + 0x114 * 0x114-stride));
     else: FUN-002f0150 (write-as-DMA-arg-2 + 0x10-len!). */
u32 StuntRec_mini_002f2e40(u64 self, u32 p2, long p3, long p4, u32 p5, long p6) {}

/* 002f2fa0 (156B) get-stunt-score-by-idx (param_2-bit-idx-pack):
     param_2 == -1: 0xc2d20000 (-93.0-float-invalid!); 
     si FUN-002f4da0-invalid: 0xc2e00000 (-112.0!); si-VÁLID: fun-per-de-(
       idx-0x1e0-page-0x14-0x-0x-0x-string-field-0xa3c-value! */
u32 StuntRec_getScore_002f2fa0(int self, long p2) {}

/* 002f3040 (336B) set-stunt-flag-bit3 (per-param_2-idx-pack):
     params-if-invalid; бит-3-de-field-0xa30-0-be2-set-per-match; TR регистр-rec;
     0x-rec-stride-0x114-of-parent-0x9888-list (0x10-type); */
u32 StuntFlag_setBit3_002f3040(u64 self, long p2) {}

/* 002f3190 (240B) set-combo-flag-bit3-дюко-nom-0x-0x-0x-0x-0x0 - «- «- «- 3-«;
     (param_3-bit-0 << 0x3): ambos-combo-entries (verm-aaa-0x-a30 (fields);
     unregister-0-«-«-«-«-«-rec 0x-la-stowed! */
u32 StuntFlag_comboSetBit3_002f3190(int self, long p2, byte p3) {}

/* 002f3280 (596B) CLENGE-STANCET (per-params: **

     (param-5-0x-0x-0x-«-«-«-«-«-params-…-«-“-“-“-«-«-«-«-«-“-“-«= -«-«-«-«-«-«-«-«-800x(rest-of-0x-«)
     -en-FUN-002f1090-s y-re-fun-«-«-«-«-«-«-; + rec-field]";
u32 StuntFlag_clear_002f3280(u64 self, long p2, long p3, long p4) {}

/* 002f34e0 (112B) SELECT-STUNT-slot (Cursor-idx-find (0x-0x-0x-0x-0x-0x-0x :

     FUN-002f0370 - si-ok: field-0x9c4 = idx; FUN-002f0150 (write-DMA-arg-0x1a);
     return-idx << 0x10! (bit-.Diff-FUN-CDS; */
int StuntSlot_select_002f34e0(u64 self) {}

/* 002f3550 (52B) SELECT-STUNT-slot-dir (param_2-idx-pack: (write-DMA-0x1b-arg). */
u64 StantSlot_selectDir_002f3550(u64 self, long p2) {}

/* 002f3590 (56B) SELECT-slot-dir-idx-b (arg-param_2, write-DMA-0x1c-arg). */
u32 StantSlot_selectDirB_002f3590(u64 self, long p2) {}

/* 002f35d0 (100B) CLEAR-slot + DMA-arg-0x1e-idx-pack-write (args: (param_2 + 
     0x-0x-0x9c4 = -1-reset!); */
u32 StantSlot_freeIDA_002f35d0(u64 self, long p2) {}

/* 002f3640 (60B) select-slots-by-idx-arg-check (write-DMA-arg-0x1f-idx). */
u64 StantSlot_selectIdxB_002f3640(u64 self, int p2) {}

/* 002f3680 (1424B) STANTS-DUAL-STATE (with-2-simul-relations-2x-0x-0x-0x-0x-is:

     "-el-"-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«-«--»-«- «-0x-«-«-“-“-«-«-«-«-«-«-«... (the-main-function-with-
     -multiplexed-rule-checker). */
u32 TrackTbl_combo_002f3680(u64 self, ulong p2, long p3, long p4, u64 p5, long p6,
                            long p7, int p8, int p9) {}

/* 002f3c10 (208B) stunts-SELECT-MODE: fun-func-C (write-DMA-arg-0x21+ (de-args
   (0x-0x-0x-0x-0x-0x-0x-*"; */
void TrackTbl_modeSel_002f3c10(u64 self, ulong p2) {}

/* 002f3c90 (52B) stunts-tick (fun-alarm-0x-0x-0x-26-“-«-«-«-«-«-«-«-“-0x-0x-«: */
void TrackTbl_tick_002f3c90(u64 self) {}

/* 002f3cd0 (60B) stunts-release-page-mode (with (field-0x-dc-prefix-args): */
void TrackTbl_modeRelease_002f3cd0(u64 self) {}

/* 002f3d00 (60B) get-of-field-0x-0x-0x-idx-of-parent-0x5c, idx y (return-the-scoped-0x0x */
u32 TrackTbl_getPageCnt_002f3d00(int self, int idx) {}

/* 002f3d40 (60B) el diseño-and-add-track-of-the-parent-field-0x-«-«-«-«-«»: */
void TrackTbl_addNewTrack_002f3d40(int self) {}

/* 002f3d80 (132B) del campo-0x-«-«-persnedlate-itemológico-re funkciió. */
u64 TrackTbl_persnoreeItems_002f3d80(int self) {}

/* 002f40f0 (200B) release-of-0x0x-0x-0x-«-«-0x args-num-c после-cras. */
void TrackTbl_releasePage_002f40f0(int self) {}

/* 002f3c10-variant-of-elite-función (con-field-0x497 - el-name-args-filelud eid): */
void TrackTbl_selModeCache_002f3c10_c(u64 self, ulong p2) {}

/* 002f3c90-tick (with (parent-«-header-pool-pool-pairs +-0x-«-«-«-«-«-«-«)-(“-
    ហ-«-«-«-«-«-«-«-«-«-«-«-«-0x0 (fun-«-of-«-0x00x0098-x-function punishing el-унд?). */
void TrackTbl_tickB_002f3c90_b(u64 self) {}

/* ===== CL8: Quadzilla-Event-Treasure 0x2d0470..0x2d0750 ===== */
/* 002d0470 (200B) treasr-get-field (per-param呼叫-“-«-«-кож-from）; */
u64 Treasure_get_002d0470(u64 self) {}

/* 002d0590 (215B) per-treasure-invert-sign-check (0x-«-«-la: */
u32 Treasure_getB_002d0590(u64 self) {}

/* 002d06a0 (80B) refresh-checker-per (dir (per-“-“-«-«-«-«-«-«-«-«-«-"-«-«-«-«-«-. */
void Treasure_tick_002d06a0(u64 self) {}

/* 002d0750 (80B) more-checks (of-per-proceses-cade-t); */
void Treasure_checkItems_002d0750(u64 self) {}

/* ===== CL9: QuadzillaOverlayManager (0x2ebe00-0x2efbe0) ===== */
/* 002ebe00 (260B) OVERLAY-ctor (con-parent-vtable-init-args):
     base: field 0x-«-«-«-«-«-«-«-«-«-0x-«-0x-great-l (0x color-pack-field; on-“-«-0x-0x-«-«-“-«-«; */
u64 Overlay_ctor_002ebe00(u64 self) {}

/* 002ec310 (260B) OVERLAY-DTOR: (field-0x-«-«-«-0x-« -0-«-«-«-«-«-«-«
     vtable (0x-0x-«-«-“-«-«-«-«-«-«-«-“-«-«-«-1). */
u64 Overlay_ctorFull_002ec310(u64 self) {}

/* 002ed170 (260B) OVERLAY-parse (de-morep) ...
   - 0x-«; 
   -0x-...

Y-«-«-«-«-«-«-«-«-0x-0
  (per-parent-if-0x0x»-«-«-«-4-“-“-“-“-“-«-«-«-«-«-if.)
void Overlay_parseMain_002ed170(u64 self, u64 buf) {}

/* 002edf00 (260B) OVERLAY-update (per-field-0x-0x-0x-«-«-«-«-«-«-«-“-«-“-«-«-«-«-«-;) */
void Overlay_update_002edf00(u64 self, u64 buf) {}

/* 002ef040 (260B) init-args-of-overlay-mode */
void Overlay_init_002ef040(u64 self) {}

/* 002ef6f0 (260B) per-parent-“-«-«-«-«-3-…-«-“-“-«-«-«-«; */
void Overlay_scaleUpdate_002ef6f0(u64 self) {}

/* 002efb70 (260B) del-case-checks (of-per-scaled-parent-last-[child]. */
void Overlay_checkKids_002efb70(u64 self) {}

/* 002efbe0 (260B) per-tick-of-parent (con-multiple-matrix-pkgs (m+ + */
void Overlay_tickParents_002efbe0(u64 self) {}

/* ===== CL10: RainbowPS2Snd internal (0x2f1130../0x2f1ca0) ===== */
/* 002f1130 (260B) SND-CTX-config-load (parse de-tags-per-“-«-«-«-«-«-«
     (invalid-fail-args-docs ultimat-common!..):
 void RainbowSnd_loadCtx_002f1130(int self) {}

/* 002f1a20 (260B) SND-REFRESH-SETUP-style (per-(field-X cab (fnd-*/
void RainbowSnd_setupB_002f1a20(int self) {}

/* 002f1ca0 (260B) SND-SELECT-PAGE-CHECKS
/*
void RainbowSnd_selectMember_002f1ca0(int self) {}

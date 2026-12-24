/* IK_Solution - 30 funcs (widget/draw/dispatch/mesh-pool-alloc helpers)
 * globals: DAT_00408398/004083a0 (stringtable mgrs)  iRam00489038 (game ctx)
 *     iRam0048a1e0 (screen-config) DAT_00408680 (debug-toggle) DAT_00408368
 * vtables: 0x45d910 (icon-widget)
 * mem-pool: FUN-00103e30 (alloc) / 00103df0 (free) / 00103ee0 (alloc) /
 *     00103e70 (free) - 0x437750/0x437770 context tags
 */

/* ==== A: ContainerQueue (0x002b44d0..0x002b4680) ==== */
/* 002b45f0 (140B) queue-push-front (FUN-00103e30 (0xc, 0x437750, 0x49); node {val,
     next=0, prev=0} linked at p1[1] (head); p1[0]++) */
void Queue_pushFront_002b45f0(int *q, u32 val) { /* push-front */ }
/* 002b4680 (140B) queue-push-back (same but linked at p1[2] (tail); tag 0x39) */
void Queue_pushBack_002b4680(int *q, u32 val) { /* push-back */ }
void Queue_clear_002b44d0(u64 q) { /* clear (pop all) */ }
/* 002b4510 (104B) queue-pop-back (p1[2] (tail); follows next; FUN-00103e70; p1[0]--) */
u32 Queue_popBack_002b4510(int *q) { /* pop-back */ }
/* 002b4580 (104B) queue-pop-front (p1[1] (head); follows prev; FUN-00103e70; p1[0]--) */
u32 Queue_popFront_002b4580(int *q) { /* pop-front */ }

/* ==== B: icon-widget (0x002b47a0..0x002b48b0) ==== */
/* 002b47a0 (76B) icon-event-notify (widget lookup via DAT_00408398+0x1c table;
     FUN-001bfd70 (widget_idx, 0x2b4710, self)) */
void IconEvent_notify_002b47a0(u64 self) { /* event-notify */ }
/* 002b47f0 (188B) icon-init (zeroes f-0x0/0x4/0x8/0xc/0x3c (puVar1[0xf]);
     f+0x20 = u16 <<0x18 | 0xffffff (color-default 0xff); f+0x24/0x28/0x2c/0x30 =
     0x3f800000 (scale 1.0); clear f+0x40-bit0/1/2; f+0x44/0x48 = 0) */
u64 IconInit_002b47f0(u64 self) { /* icon-init */ }
/* 002b48b0 (112B) icon-destroy (release via vptr+0x8 CALL (child+0x3c, 1);
     FUN-00103e70 if arg2) */
long IconDestroy_002b48b0(long self, short p2) { /* icon-destroy */ }

/* ==== C: icon-draw / setup (0x002b4bd0..0x002b5770) ==== */
/* 002b4bd0 (780B) icon-draw (FUN-00343de0 (mtx); if bit0 set: FUN-002b4ee0 - unload
     then rescale f+0x1c/0x20/0x24/0x28 by (0x14/0x18); f+0x48 auto-detect needs
     both mode (1 = FUN-002b47a0-style detection) else FUN-00343e80 (fun straight);
     build VU0 quad-strip (uStack_68/0x6c/0x48 etc) with u16-col (7 hex bits) and
     alpha (`bit 7` pos) - FUN-00342ad0 + vptr-0xc CALL; TAG-check (0x10 bit1/2); */
void IconDraw_002b4bd0(u64 self) { /* icon-draw */ }
/* 002b4ee0 (72B) icon-cache-lookup (DAT_004083a0-index-x-0x10 + DAT+0x3c + 0x1c+4) */
u32 IconCache_lookup_002b4ee0(int self) { /* cache-lookup */ }
/* 002b4f30 (152B) screen-object-init (FUN-00220090; vtable 0x45d910; zero fields
     and scale-init 1.0 + 0xff alpha) */
u64 ScreenObjInit_002b4f30(u64 self) { /* screen-object-init */ }
/* 002b4fd0 (156B) screen-object-destroy (vptr-CALL (child+0x3c, 1); FUN-00103f20 (f+
     0x44); FUN-002200b0 (self, 0); FUN-00103e70) */
long ScreenObjDestroy_002b4fd0(long self, short p2) { /* screen-object-destroy */ }
/* 002b5320 (464B) icon-draw-centered (Icon-internal-003442d0 (f+0x44, f+0x40);
     mode (f+0x38: 0..4) -> VU0 quad as x2x2 = (2,2)*;FUN-00343570 + vptr-0xc CALL +
     FUN-00344430 - release-icon-cache) */
void IconDrawCentered_002b5320(int self) { /* icon-draw-centered */ }
/* 002b5510 (60B) set-string (FUN-00370160 (f+0x44, str, f+0x48); null-terminator) */
void IconSetStr_002b5510(int self, u64 str) { /* set-string */ }
/* 002b5550 (172B) set-string-fit (Icon-internal-003442d0; FUN-003446c0 (p3 / f+0x28,
     icon); FUN-00370160 - clamp to f+0x48) */
int IconSetStrFit_002b5550(int self, u64 str, int p3) { /* set-string-fit */ }
/* 002b5610 (116B) get-string-width (FUN-003444a0 (icon); f+0x28 * fVar + 0.5) */
int IconGetStrWidth_002b5610(int self) { /* get-string-width */ }
/* 002b5770 (116B) get-string-height (FUN-00344750 (icon); f+0x28 * fVar + 0.5) */
int IconGetStrHeight_002b5770(int self) { /* get-string-height */ }
/* 002b57f0 (96B) transform-init (VU0-zero of f-0x20..-0x10; scale 1.0; mode f+0x40 =
     3; f+0x44/0x48/0x4c = 0) */
u64 TransformInit_002b57f0(u64 self) { /* transform-init */ }
/* 002b59b0 (68B) transform-destroy (FUN-00103e70 if arg2) */
long TransformDestroy_002b59b0(long self, short p2) { /* transform-destroy */ }

/* ==== D: mesh-pool (0x002b5e00..0x002b6630) ==== */
/* 002b5e00 (488B) mesh-pool-switch (if DAT_00408680 != 0; mode 1/2/3/4/5 (f+0xc);
     FUN-002b6560 + FUN-002b6630; FUN-001bd690 per-pool (f+0x30 slots via f+0x4c count)) */
void MeshPoolSwitch_002b5e00(u64 self) { /* mesh-pool-switch */ }
/* 002b5ff0 (1392B) mesh-pool-init (build VU0-head at p2[1]; p2[2] = f+0x20; p2[3] =
     f+0x30; per-param_3 mesh: {VU0-prim-setup via puVar4/KICK-DMA (0x140000b0/0x10000000)},
     link per-child (f+0x14/0x18/0x24) to pool; DAT-flags per-mode (2=0x5800.., 1/4/5=
     0x6000.., 3=0x1000.., etc); close-with u16-len (param_3*3+5) + 0x30 tag) */
void MeshPoolInit_002b5ff0(int *p1, int *p2, int p3, int p4) { /* mesh-pool-init */ }
/* 002b6560 (208B) mesh-pool-mode-set (per-slot f+0x44; puVar2 = slot-idx-of-VU0-head;
     patch mode-bits per f+0xc: 2->0x5800.., 1->0x6000.., 3->0x1000..) */
void MeshPoolModeSet_002b6560(int self) { /* mesh-pool-mode-set */ }
/* 002b6630 (2480B) mesh-pool-build (f+0x11 array of per-slot meshes; VU0-xforms
     (iRam0048a1e0 z-cal 0x6c; DAT+0x1f8/0x1fc screen center); FUN-001ab3c0 (if f+0x5
     rotate-flag; fStack_4/0x8); 2x-loops i+0 (mode 5: pairs); push-verts to f+0x14/
     f+0x18 + back-padded per-i+1 (f+0x44/0x48); VU0-rsqrt (fStack_e0/dc); u8-coldecode
     (f + 0x1c->+0x8/0x4/0x0 & 0x7f) - per-pattern-args (f+0x24->u32+u32-idx);
     f+0xf (dirty-flag) = 0) */
void MeshPoolBuild_002b6630(int *self) { /* mesh-pool-build */ }
/* 002b7070 (2536B) widget-pool-build (per -mesh-draw per-screen-obj VU0-xforms with
     uStack-ofs-stage stack (30+ floats of arguments); FUN-00103c80 (0x40, ...); per-VU0-
     mul/vaddbc/vaddabc/vmaddbc/vrsqrt/vmulq/vwaitq; mtx-build (per-obj 4x4) and
     quad-strips; -param_5 - widget-set-ofs-w (236/364/408/val) */
void WidgetPoolBuild_002b7070(u64 self, u32 p2, u32 p3, u32 p4, u32 *p5) { /* pool-build */ }

/* ==== E: PSXScreenObjects (0x002b4920..0x002b5a00) ==== */
/* 002b4920 (680B) screen-object-load (f-0/+0x4 = p1/p2; bit2 (mode) = p5; FUN-
     00343de0; FUN-00103e30 (0x14, 0x437770, 0x98) + FUN-00342980; PSXIcon-internal-
   00342a40 (f+0x3c, p4, mtx); MaterialStringTable + FUN-001d2e20 (00408398/004083a0
     free); DAT-mtx-lookup-f+0x0; f+0x8/0xc = size (0x14/0x18); if idx == -1 -> bit2
     (has-None) else if -3/-4 (1024x512) else Parameterblocks (via FUN-00141630/+
     00141810/00142200/00141310 with the 0x437788/0x437790 config); FUN-0036fa00 +
     FUN-0036f788 (str-manip)) */
u64 ScreenObjLoad_002b4920(u32 p1, u32 p2, u64 self, u64 p4, byte p5) { /* obj-load */ }
/* 002b5070 (364B) text-load (f+0x40 = p2; f+0x48 = p4; FUN-00103ee0 (f+0x44);
     FUN-00370160 (str); Icon-internal-003443a0; FUN-003431e0 (f+0x3c);
   min (width, len) per FUN-0036fb98; PSXIcon-internal-003432b0 (if p3 == 0 use f+
     0x40->+0x4 else p3); FUN-00344430) */
void ScreenObjTextLoad_002b5070(int self, u32 p2, long p3, u64 p4, long p5) { /* text-load */ }
/* 002b51e0 (308B) text-set (same shape as 002b5070 but no 0x40 option)
     f+0x40 = p2; FUN-0036fb98 (p3) -> f+0x48; FUN-00370160; PSXIcon-internal-
   003432b0 (p4, icon, len)) */
void ScreenObjTextSet_002b51e0(int self, u32 p2, u64 str, u64 p4) { /* text-set */ }
/* 002b5690 (212B) get-str-width-fit (min (f+0x48, p2); FUN-00370160 (str);
     Icon-internal-003442d0; FUN-003444a0 (icon); f+0x28 * fVar + 0.5;
     FUN-00103df0 + FUN-00344430) */
int ScreenObjStrFit_002b5690(int self, int p2) { /* str-fit */ }
/* 002b5850 (348B) group-destroy (per-array-loop: vptr-0x8 CALL (child, 1) on f-0x30
     (0xc); FUN-00103df0 per f-0x44 (0x11); FUN-0034cfc0 (f-0x0, 0x2b59b0);
     FUN-00103e70 if arg2; lock/unlock vptr-CALL via iRam+0x50->24/0x28) */
long ScreenGroupDestroy_002b5850(long self, short p2) { /* group-destroy */ }
/* 002b5a00 (952B) group-init (f+0xc = p4; f+0x4 = param_3 (x2 if mode 5); f+0x0 = p2;
     alloc pool f+0x0 (FUN-00103ee0 (n*0x30+0x10) + FUN-0034d200 (f+0xe = 1));
     f+0x3c = 1; f+0x34 = f+0x4; rows f+0x48 (n/0x48 + 1 if mode 3/4/5);
     alloc row-arrays f+0x44 (0x14 per row) + FUN-0036cb20 + FUN-002b5ff0 (rows);
     f+0x30-array items via FUN-00103e30 (0x2c) + FUN-001bd0f0 + vptr-0xc CALL
     (param_5, DAT_00408368); link to f+0x10) */
u64 ScreenGroupInit_002b5a00(u64 self, int p2, int p3, int p4, u64 p5) { /* group-init */ }

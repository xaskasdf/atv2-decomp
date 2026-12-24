/* XRotate - 23 funcs (X-ray-rotate view system + UI-global/load-managers)
 * globals: uRam004a7c80 (lazy cGpffff8614), iRam004a7c70 (flag), DAT_00408620-
 *     0x638 (xray-flags), uRam0047d700 (singleton), sRam00461264 (pad-x)
 * fields: f+0x30 arg, +0x34/0x38 sub-obj (+0x70-0xac mats, +0xfc grid, +0xc0-
 *     0xc8 ids, +100 dist), +0xa6 pad-x-short
 * vtable: (rot-obj family)
 * helpers: FUN-0013a190 (fan-fetch), FUN-001a36b0/001a5e50/001a9c20/001a98a0
 *     (quad-clip chain), FUN-00254440 (rot-build), FUN-0036cb20 (zero)
 */

/* 00253fb0 (808B) BuildXrayView (copy sub-mats (+0x70-0xac, 16 u32s) -> param-2
     +0x20-0x5c; neg-scaled view (+0x198-0x19c * -8000.0 - +0xc0-0xc8) -> +0x70-
     0x7c (w 1.0); radius-sq - dist^2 (override iRam-004a7c70: DAT-00408630); fan-
     range scale (FUN-0013a190 (singleton, 2/4): min * 0.0078125 + 0.00234375, clamp
     1.0); flags (+0x80 = DAT-00408628 << 1 | DAT-00408620, +0x84 = DAT-00408638);
     f+0x8c = f+0x30-arg * scale; copy +0xc0-0xc8 -> +0x90-0x9c) */
void XRotate_BuildXrayView_00253fb0(int self, int p2) { }
/* 002542f0 (328B) WalkChain (pad-x sRam-00461264 change-gate: FUN-001a36b0 (param-2
     mesh-check): miss -> FUN-00254440 (rebuild); walk chain (f+0x30->+0x30 sub-
     mats, +0x38-sub): FUN-001a5e50 (quad-fetch (grid+0xfc)) + FUN-001a9c20 (clip
     arg-4) -> recurse; return 1) */
u32 XRotate_WalkChain_002542f0(u64 self, u64 p2, int p3, u64 p4) { }
/* 00254440 (676B) RotBuild (rebuild xray-rot (arg-2 obj: quad-fetch + per-fan
     rot-args)) */
u64 XRotate_RotBuild_00254440(int self, int p2) { }
/* 002546f0 (352B) aux-a */
u64 XRotate_AuxA_002546f0(u64 self) { }
/* 00254870 (476B) aux-b */
u64 XRotate_AuxB_00254870(u64 self) { }
/* 00254a50 (140B) aux-c */
u64 XRotate_AuxC_00254a50(u64 self) { }
/* 00254ae0 (340B) aux-d */
u64 XRotate_AuxD_00254ae0(u64 self) { }
/* 002550d0 (176B) aux-e */
u64 XRotate_AuxE_002550d0(u64 self) { }
/* 00255180 (40B) aux-f */
u64 XRotate_AuxF_00255180(u64 self) { }
/* 00255800 (124B) aux-g */
u64 XRotate_AuxG_00255800(u64 self) { }
/* 00255880 (100B) aux-h */
u64 XRotate_AuxH_00255880(u64 self) { }
/* 002559d0 (104B) aux-i */
u64 XRotate_AuxI_002559d0(u64 self) { }
/* 00255cd0 (88B) aux-j */
u64 XRotate_AuxJ_00255cd0(u64 self) { }
/* 00255d30 (96B) aux-k */
u64 XRotate_AuxK_00255d30(u64 self) { }
/* 00253f00 (176B) ObjectShadow_internal_00253f00 dtor (see family) */
long ObjectShadow_internal_00253f00(long self, short free) { }
/* 00254c40 (772B) QuadzillaUIGlobalManager_internal_00254c40 ctor-a */
u64 QuadzillaUIGlobalManager_internal_00254c40(u64 self) { }
/* 00254f50 (372B) QuadzillaUIGlobalManager_internal_00254f50 ctor-b */
u64 QuadzillaUIGlobalManager_internal_00254f50(u64 self) { }
/* 002551b0 (1616B) QuadzillaUIGlobalManager_internal_002551b0 MegaRefresh */
u64 QuadzillaUIGlobalManager_internal_002551b0(u64 self) { }
/* 002558f0 (220B) QuadzillaUIGlobalManager_internal_002558f0 ctor-c */
u64 QuadzillaUIGlobalManager_internal_002558f0(u64 self) { }
/* 00255a40 (260B) QuadzillaUIGlobalManager_internal_00255a40 ctor-d */
u64 QuadzillaUIGlobalManager_internal_00255a40(u64 self) { }
/* 00255b50 (384B) QuadzillaUIGlobalManager_internal_00255b50 ctor-e */
u64 QuadzillaUIGlobalManager_internal_00255b50(u64 self) { }
/* 00255d90 (408B) QuadzillaUILoadManager_internal_00255d90 ctor-a */
u64 QuadzillaUILoadManager_internal_00255d90(u64 self) { }
/* 00255f30 (268B) QuadzillaUILoadManager_internal_00255f30 ctor-b */
u64 QuadzillaUILoadManager_internal_00255f30(u64 self) { }

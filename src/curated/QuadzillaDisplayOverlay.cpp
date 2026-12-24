/* QuadzillaDisplayOverlay - 11 funcs (display-screen overlay-manager objects)
 * mem-tags: 0x43adf0/0x5a3/0x5a4/0x5a8-0x5aa/0x5c7/0x5cd-0x5d4/0x5fd/0x606-0x654/
 *     0x656/0x661/0x66b/0x66c
 * tables: 0x43ae08-0x43aef0 (per-glyph settings), 0x43a598 (widget-roster),
 *     4.656613e-10
 * helpers: FUN-001a98a0 (trans-obj-ctor), FUN-001039d0 (mem-init), FUN-00141bb0
 *     /00141810/001421b0/00142150/00142200/00142330/00141ca0/00142250 (per-item
 *     -parse), FUN-00103d80/00103e30 (allocs), FUN-002b47f0/002b48b0/002b4920/
 *     002b4f30 (PSX-screen-object-ctor), QuadzillaOverlays_internal_002e0310/
 *     002e0770/002e0580/002ef6f0 (fetch), PSXScreenObjects_internal_002b4920,
 *     FUN-001cdc30/001cde00/fonts, FUN-001ae660/001ae050 (font-idx), FUN-002df
 *     350/002df2d0, FUN-002e02e0, FUN-002ebb80 (draw-dir), FUN_001b10d0, FUN_
 *     00105b30/00105c10 (PhysicsResponse base), FUN-00103e70 free
 * vtable: 0x45f280
 */

/* 002e00c0 (196B) tag-pos-apply (child vptr+0x24 (<x>=[arg-2 + child+5/6-scaled])
     offset-node-top-left); if child +7/8 skip: vptr+0x4c same) */
void QuadzillaDisplayOverlay_tagpos_002e00c0(int *child, int x, int y) { }
/* 002e0190 (84B) ligh-obj-ctor (kids FUN-001a98a0 x2 into +4-10 / +c-18; kids
     +0 = 0; kid+0x14 = 0xff; kid+0x18 = 0) */
u64 QuadzillaDisplayOverlay_lighobj_002e0190(u64 self) { }
/* 002e01f0 (96B) ligh-obj-dtor (release child by FUN-002b48b0 + ref-arg; free-
     arg) */
long QuadzillaDisplayOverlay_lighobj_002e01f0(long self, short free) { }
/* 002e0250 (140B) ligh-obj-setpos (child f+0*0x0f; child +4/8 = x/y + f+3/4 ligh
     pos (x/y + kid+3/4); write to *child+0x34/0x38) */
void QuadzillaDisplayOverlay_lighobj_002e0250(int *child, int x, int y) { }
/* 002e02e0 (40B) ob-ctor (kids 8 x u32 = 0) */
u64 QuadzillaDisplayOverlay_ob_002e02e0(u64 self) { }
/* 002e0480 (120B) overlay-obj ctor (FUN-00105b30 base, arg-3; vtable 0x45f280
     at obj+8; obj at 0x30/0x34 = 0; obj+0x38 = -1; obj+0x40 = p2; obj+0x44/48
     = -1; obj+0x4c bit0 = 1) */
QuadzillaDisplayOverlay::QuadzillaDisplayOverlay(u64 self, u32 p2, u64 p3) { }
/* 002e0500 (124B) overlay-obj dtor (vtable; if obj+0x3c QuadzillaOverlays_
     internal_002e0310 (obj, 1); obj+0x3c = 0; FUN-00105c10 base; free-arg) */
QuadzillaDisplayOverlay::dtor(long self, short free) { }
/* 002e06c0 (164B) LoadGeometry (inst: FUN-00141810, then FUN-001421b0 arg-0x4
     3ae08) fail-return-0; obj+0x48 = count-1; obj+0x38 = p4 (state); func-
     001039d0 settings (0x104, 0x43ae20, count); QuadzillaOverlays_internal_
     002e0770 (obj, geometry-obj, settings) load-mode) */
QuadzillaDisplayOverlay::LoadSettingsDisplayOverlay(u64 self, u64 p2, u64 p3, u32 p4) { }
/* 002e0310 (368B) ligh-obj release (walk obj count f+8 (obj[0] arr): child 
     release via FUN-002e01f0; walk obj[1] set-count f+c: FUN-002df350 (child);
     release obj[0] (0x43adf0/0x5a3), obj[0x10] (tag 0x5a4), obj[1] (0x5a8),
     obj[0x14] (0x5a9), obj[0x18] (0x5aa); free-arg) */
u64 QuadzillaOverlays_internal_002e0310(long obj, short free) { }
/* 002e0580 (312B) SetScreen (obj+0x38 = p4; alloc 0x20 tag 0x43adf0/0x5c7 ->
     FUN-002e02e0 -> obj+0x3c; obj[0] set-arr = p2; obj[1] count = p3; alloc
     4x-u32 (tags 0x5cd-0x5d2/0x5cd-0x5d4) at obj[0][0]-[2]...next-paste) */
QuadzillaOverlays_internal_002e0580(u64 self, u32 p2, u32 p3, u32 p4) { }
/* 002e0770 (3264B) LoadScreen (alloc 0x20 tag 0x43adf0/0x5fd -> FUN-002e02e0 ->
     obj+0x3c; obj[0] = FUN-001421b0 (0x43ae38); obj[1] = 0x43ae48; alloc 4x-u32
     tags 0x606-0x607 / 0x608-0x60b / 0x60cd / 0x652-0x654; walk obj[0][0] arr:
     count-1: FUN-1039d0 (0x104, 0x43ae50, i+1); FUN-00142150 (0x43a598, 0x104);
     ligh-obj (FUN-103901); child (FUN-10366b) -> arr[i]: FUN-002b47f0 (obj
     sel fetch) [FUN-002b4920 (0, 0, settings 0x104)]; QuadzillaOverlayManager_
     internal_002ef6f0 (ob, 0x104); FUN-1039d0 (0x43ae60); FUN-00142330 (x-
     tags 4-floats): *child +8-0xc = f-0x23c/0x234 (arg-pos) + 0x1c-0x28 (the 
     4u); mode+0x40 bit0 = 1; FUN-1039d0 (0x43ae70): child +8 (splitsize arg-
     1 [&2i]) * 0x20 = FUN-00142330 (f-stack) child +0xc = f-0x23c; tags
     FUN-1039d0 (0x43ae80): child +0xc = f-arg-1 + 0x18; FUN-1039d0 (0x43ae90):
     child +0x18 = 0x1 (defaults 1.0); FUN-1039d0 (0x43aea0): child +0x14 =
     rgb-mode-0xff (per-FUN-1039d0 0xff); FUN-1039d0 (0x43aeb0): child +0x14-
     digit; FUN-1039d0 (0x43aec0): child +0x30 = 1, FUN-1039d0 (0x43aed0): child
     +0x2c: FUN-1039d0 (0x43aee0-suite): child +0xc/8 (in-float mode); obj[1]
     count-1: FUN-1039d0 (0x43af00); ligh-obj (func-001039d0 settings 0x104);
     if ret == -1: fonts (FUN-001cde00 (cfg+0x2a4, 1)); FUN-001cdc30; ligh-obj
     (fun-00103e30 0x4c/0x661); child vptr+0xc (0xc) fetch-float; child vptr+
     0x24 (0x28) fetch-float; FUN-1039d0 (0x43af10): child vptr+0x14 = f-arg-1
     + 0x18 = f-arg-2; FUN-1039d0 (0x43af28): child +0x14 = f-arg-1; FUN-1039d0
     (0x43af40) + 0x18 = f-arg-1 (* ret-2); FUN-1039d0 (0x43af58): FUN-1039d0
     (0x43af68): child vptr+0x34 (ret >= 0) -or-arg; FUN-1039d0 (0x43af70-78):
     rgb-mode-0xff; FUN-1039d0 (0x43af78-switch); suite ret-0x14 = ret-arg; etc
     fun-positions: child + 0x30-0x34 = 0x0 / 0.7853982-tag-fill (vptr+0x5c 1.0);
     walk obj[0][2] (tags 0x5df 4x-u32): mode = 1; walk obj[1][3]-tags (4x-u32):
     mode = 1) */
QuadzillaOverlays_internal_002e0770(u64 self, u64 p2, u64 p3) { }

/* ViewportFade - 12 funcs (viewport fade controller + fx variants)
 * globals: (none direct beyond base)
 * fields (fade): f+0x30 sprite, +0x34 t, +0x38 duration, +0x3c alpha, +0x40 mode;
 *     (variant): f+0x48-0x58 (5 args)
 * vtables: 0x455560 (fade), 0x455460 (variant)
 * helpers: FUN-00105b30/00105c10/00106230/001064b0 (PhysicsResponse base), FUN_
 *     002b48b0 (PSX-screen release), FUN-00103e70 free
 */

/* 001d4050 (76B) ctor (FUN-00105b30 base; vtable 0x455560 at obj+8; f+0x30/0x34 =
     0; f+0x38 = 1.0; f+0x3c/0x40 = 0) */
ViewportFade::ViewportFade() { }
/* 001d40a0 (120B) dtor (vtable; release f+0x30 (FUN-002b48b0); FUN-00105c10 base;
     free-arg) */
long ViewportFade::VideoFXManagerDelThis(short free) { }
/* 001d4120 (8B) SetMode (f+0x40 = arg-2; FUN-00106230 base) */
void ViewportFade_SetMode_001d4120(int self, u32 p2) { }
/* 001d4130 (8B) ResetT (f+0x34 = 0) */
void ViewportFade_ResetT_001d4130(int self) { }
/* 001d4140 (128B) Tick (if f+0x3c < 1.0 and f+0x38 != 0: f+0x34 += dt; f+0x3c =
     clamp (f+0x34 / f+0x38, 0..1.0); FUN-001064b0 base) */
void ViewportFade::Tick(float dt, int self) { }
/* 001d4790 (76B) Variant-ctor (FUN-001d4050 base; vtable 0x455460 at obj+8; f+
     0x48-0x54 = 0; f+0x58 = 1) */
u64 ViewportFade_Variant_001d4790(u64 self) { }
/* 001d47e0 (164B) aux-variant-a */
u64 ViewportFade_AuxA_001d47e0(u64 self) { }
/* 001d4b20 (196B) aux-variant-b */
u64 ViewportFade_AuxB_001d4b20(u64 self) { }
/* 001d4bf0 (64B) aux-variant-c */
u64 ViewportFade_AuxC_001d4bf0(u64 self) { }
/* 001d4c30 (144B) PSXSurfaceGeometryInstance_internal_001d4c30 dtor (see family
     in PSXSurfaceGeometryInstance.cpp) */
long PSXSurfaceGeometryInstance_internal_001d4c30(long self, short free) { }
/* 001d4890 (320B) VideoFXManager_internal_001d4890 ctor-a */
u64 VideoFXManager_internal_001d4890(u64 self) { }
/* 001d49d0 (324B) VideoFXManager_internal_001d49d0 ctor-b */
u64 VideoFXManager_internal_001d49d0(u64 self) { }

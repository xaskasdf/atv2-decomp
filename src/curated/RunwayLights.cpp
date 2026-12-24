/* RunwayLights - 13 funcs (runway-lights renderer + radar-cord variant)
 * globals: DAT_00404818 (+0x270 slot-idx), uRam004a9510-0x54 (default vecs),
 *     s_RadarIcon_Racer_0043b100, 0x43adf0/0xd32/0xd73 (tags), 0x406ad0 (tex-prefix)
 * fields (light-obj): f+0x1d0/0x1e0/0x1f0 quats (base/cur/dir), +0x200 t, +0x204/
 *     0x208 (slot-idx/model), +0x58 sub; (lights-list): f+0x50-0x68 arrs
 * vtables: 0x45ee60/0x45ee68 (light-obj), 0x45ede0 (lights-list), 0x45ed60 (radar)
 * helpers: FUN-001b10d0/001b1430/001b2390 (PSXRenderableObject), FUN-0016ac10/
 *     001657c0/00164dd0 (model-xform), FUN-001064b0/00106370 (base), FUN-002e0480
 *     /002e0500 (display-obj), FUN-002eb720/002eb510/002eb540/002eb750/002eb850
 *     (icon-lists), FUN-002b48b0 (sprite-release), FUN-00103f20/00103e30/00103e70
 *     (free), FUN-002b47f0 (sprite-alloc), PSXScreenObjects_internal_002b4920,
 *     QuadzillaOverlayManager_internal_002ef6f0, FUN-0036fa00 (string-swap)
 */

/* 002e5d40 (60B) TickGate (if f+0x1d4 == cfg+0x270 slot: FUN-001b2390 (render);
     else 1) */
u64 RunwayLights_TickGate_002e5d40(int self) { }
/* 002e5d80 (144B) LightObj-ctor (FUN-001b10d0; vtables 0x45ee60/0x45ee68; VU0-
     zero sqc2 f+0x1d0/0x1e0/0x1f0; f+0x208 = 0; f+0x200 = 0.9 (0x3f666666); copy
     uRam004a9510-0x1c x2 -> f+0x1d0-0x1ec + uRam004a9540-0xc -> f+0x1f0-0x1fc;
     f+0x204 = 0) */
u64 RunwayLights_LightObj_002e5d80(u64 self) { }
/* 002e5e10 (68B) LightObj-Load (f+0x208 = arg-3; f+0x204 = arg-4; FUN-001b1430
     (model-load); return self + 8) */
int RunwayLights_LightObjLoad_002e5e10(long self, u64 p2, u32 p3, u32 p4) { }
/* 002e5e60 (296B) LightObj-Tick (f+0x200 t += dt; if >= 0.9: reset cur <- base,
     t = 0; drift (dt * 16.0 * dir-vec f+0x1f0-0x1f8) -> f+0x1e0-0x1e8; FUN-0016ac
     10 (f+0x208 model-xform); f+0x1e4 += 1.5; FUN-001657c0 (set-pos) + FUN-00164
     dd0 (set-dir); FUN-001064b0 (f+8 base)) */
void RunwayLights_LightObjTick_002e5e60(float dt, u64 self) { }
/* 002e5f90 (60B) TickGate2 (if f+0x204 == cfg+0x270: render) */
u64 RunwayLights_TickGate2_002e5f90(int self) { }
/* 002e5fd0 (20B) SetVecs (f+0x1d0 = param-2 quat; f+0x1f0 = param-3 quat) */
void RunwayLights_SetVecs_002e5fd0(int self, u32 *p2, u32 *p3) { }
/* 002e5ff0 (132B) LightsList-ctor (FUN-002e0480 base; vtable 0x45ede0 at obj+8;
     FUN-002eb720 (f+0x68 icon-list init); f+0x50-0x64 = 0; f+100 = 0; Contai
     nerList_internal_002eb750 (5, 0x10)) */
RunwayLights::RunwayLights() { }
/* 002e6080 (216B) dtor (vtable; release f+0x50 bkg + walk f+0x68 icons (FUN-002b
     48b0); FUN-00103f20 (f+0x70); FUN-002e0500 base; free-arg) */
long RunwayLights::RunwayLightsDelThis(short free) { }
/* 002e64b0 (276B) ProjectIcons (walk f+0x68 icons: screen-x = clamp (f+0x8c +
     (racer+0x720-x) / f+0x9c-scale, f+0x8c..f+0x94); screen-y = clamp (f+0x90 +
     (f+0x80 - racer+0x728) / scale, f+0x90..f+0x98) -> icon-pos pair) */
u32 RunwayLights_ProjectIcons_002e64b0(int self) { }
/* 002e65d0 (168B) Tick (if f+0x4c bit0 clear: MarkDirty; else: FUN-002b4bd0
     (bkg refresh); walk icons backwards: FUN-002eb850 fetch + bit0x1-active ->
     FUN-002b4bd0 (icon refresh); MarkDirty) */
void RunwayLights::Tick(u64 self) { }
/* 002e6680 (268B) Radar-ctor (FUN-002e0480 base; vtable 0x45ed60; FUN-002eb720 +
     FUN-002eb510 (f+0x8c lists); VU0-zero sqc2 f+0xb0; f+0x50/0x54/0x70 = 0;
     f+0x58-0x68 slots = 0; f+0x6c/0xa4 = 0; FUN-002eb540 (0x32, 0x10) + FUN-002eb
     750 (5, 0x10); f+0xa0 = 0; f+0xc0 = 320.0 (0x43a68000), f+0xc4 = 33.0
     (0x42040000); f+200 = f+0xc0 / f+0xc4) */
QuadzillaRadar::QuadzillaRadar() { }
/* 002e6160 (560B) QuadzillaOverlays_internal_002e6160 ctor-full (if f+0x44 == -1:
     = 5; FUN-002e06c0 (display-load); alloc bkg (0x43adf0/0xd32) + FUN-002b47f0 ->
     f+0x50; save/restore s_textures__00406ad0 prefix (FUN-0036fa00 swap); PSXScreen
     Objects_internal_002b4920 (arg-4) + overlay-mgr; copy param-5 pair -> f+0x7c-
     0x88; f+0x9c = dy / bkg+8-width; walk event +0x88 racers (skip in-event via
     +0x554, color by idx or 0xffffff): QuadzillaOverlays_internal_002e6390 (icon);
     if single-player (cfg+0x10 == 1) and +0x38-goal: icon (0xff808080-gray)) */
QuadzillaOverlays_internal_002e6160(u64 self, u64 p2, u64 p3, u64 p4, u64 *p5, int p6, int p7) { }
/* 002e6390 (180B) AddIcon (FUN-002eb7d0 grow f+0x68; alloc sprite (0x43adf0/0xd73)
     + FUN-002b47f0 -> f+0x54 [count-1]; PSXScreenObjects (s_RadarIcon_Racer) +
     overlay-mgr; icon +0x14 = param-3 color) */
void QuadzillaOverlays_internal_002e6390(int self, u64 p2, u32 p3) { }

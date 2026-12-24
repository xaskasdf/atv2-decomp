/* SceneParticleEmitter - 10 funcs (emitter-slot-vtable dispatch + toy-pool)
 * globals: iRam00489038 (game ctx); fRam004a7b10/0x14/0x18 (trigger-center-check)
 *     fRam004a7b30 fRam00489038-0x180-0x18c (camera/xform)
 * vtables: 0x458f50 (emitter-head) 0x458ed0 (group)
 * mem-tags: 0x42ec60 (scene-icon-pool) 0x42f2b0 (xml-xml)
 */

/* 00242120 (1408B) emitter-cfg-load (switch on f+0x8: mode 0xd/0xc/0xb/9/8/2/1/0:
     FUN-001a19d0/001a0d00/0019f420/0019e9b0/0019dfa0/0019d700/0019ceb0/0019c120
     (obj, emitters-phase-idx (param_2+0x4a4), str-f+0x210, p4, f+0x320);
   if param_4 == 0: FUN-0019ab90 (FUN-0019cfd0 for mode 1) x2; if f+0x10 == 0:
     vptr-0x84/0x18 CALL else 0x80/0x20 CALL; returns 1) */
u32 EmitterLoad_00242120(int self, int p2, u64 obj, long p4) { /* load-cfg */ }
/* 002426a0 (60B) emitter-head-ctor (FUN-00105b30; vtable 0x458f50; f+0x30/0x34 = 0) */
u64 EmitterHeadCtor_002426a0(u64 self) { /* emitter-head-ctor */ }
/* 002426e0 (208B) emitter-head-dtor (FUN-00241020 (obj, 1) per f+0x34 (f+0x30
     count); FUN-00103f20 (f+0x34); FUN-00105c10 + FUN-00103e70) */
long EmitterHeadDtor_002426e0(long self, short p2) { /* emitter-head-dtor */ }
/* 002429d0 (188B) emitter-find-mode (walk f+0x34 (f+0x30 count); FUN-003703a8
     (str-f+0x78, str); if f+0xc == 1 (mode-check): return f-0); */
u32 EmitterFindMode_002429d0(int self, u64 str) { /* find-mode */ }
/* 00242a90 (60B) group-ctor (FUN-00105b30; vtable 0x458ed0; f+0x30/0x34 = 0) */
u64 GroupCtor_00242a90(u64 self) { /* group-ctor */ }
/* 00242ad0 (212B) group-dtor (per-slot (f+0x34, f+0x30 count): FUN-00103f20 (slot-
     f+0x160); FUN-00103e70 (slot); FUN-00103f20 (f+0x34); FUN-00105c10 + FUN-00103e70) */
long GroupDtor_00242ad0(long self, short p2) { /* group-dtor */ }
/* 00243450 (2096B) group-draw (VU0-init of 8x float4 stack slots; per-lod-of-camera
     via iRam00489038+0x180-0x18c; walk f+0x34 (f+0x30 count) per-node f+0x160
     array (f+0x104 count); if node-f+0x15c (via +0x4->+0xa4 -> sGpffff8370) or
     unset: FUN-00165ad0 (idx, mtx); VU0-vec-diff / VU0-rsqrt (FUN-00165420/001b72
     x2 FUN_001ab720); compute-od (FUN-0012b550 (fStack_40, mtx, emitters-mtx,
     prm)); FUN-00164f60 (obj, 0, mtx, mtx2, 0, 1, 0) via
     FUN-00166950/00166970; f-0x114/0x110/0x10c - fade-in/out by distance- (FUN-
   001b42e0); FUN-00168120 (obj); FUN-00106240) */
void GroupDraw_00243450(u64 self) { /* group-draw */ }

/* ==== B: Toy plug-ins (0x002427b0..0x00242ff0) ==== */
/* 002427b0 (392B) toy-parse-particles (FUN-00141810 (0x42f2b0); FUN-001421b0
     (0x42f2d0, 0, count); grow f+0x34 (FUN-00103ee0 / + FUN-00103cf0 per-anims
     n<<2); per-slot (FUN-001039d0 0x42f2f0 idx) + FUN-00141810 + FUN-00103e30
     (0x18, 0xa59) + FUN-00241000 + vptr-CALL-0x8 (child, xml)) */
u32 ToyParseParticles_002427b0(Scene *self, u64 xml) { /* toy-parse-particles */ }
/* 00242bb0 (1076B) toy-parse-emitter-blocks (FUN-00141810 (0x42f310); FUN-001421b0
     (0x42f330, 0, iStack_14); grow f+0x34 per-new (FUN-00103ee0 / FUN-00103cf0);
   per-slot (FUN-001039d0 (0x42f350, idx); FUN-00142150 (0x42ee78->0x42eb38, str);
     FUN-001421b0 (0x42f270); FUN-00142200 (0x42eed8/0x42eee8/0x42f368);
     FUN-00142250 (0x42f378/0x42f060/0x42ec20/0x42ec28, 0x4a7b10) 4x float4;
     FUN-00103e30 (0x170, 0xad6) idx; VU0-zero (f+0x120/0x130/0x140/0x150);
   FUN-00370160 (f-0x0->obj-f+0x0, str-f+0x130) min 0x103;
     f+0x104 = count; f+0x10c/0x110/0x114 = radius/range/rec;
     FUN-00103e30 ((iStack_10 == 0 ? 4 : iStack_10<<2), 0xae3/0xae7) -> f+0x160)) */
void ToyParseEmitterBlocks_00242bb0(int self, u64 xml) { /* toy-parse-emitter-blocks */ }
/* 00242ff0 (1116B) toy-bind-particles (per-f+0x34 (f+0x30 count); if f+0x104 == 0:
     FUN-001039d0 (0x42ed88); FUN-00103e30 (0x1d0, 0xb02) + FUN-001b10d0; child+
     0x168->vptr-0xa4 CALL (str); mut-str FUN-00370160 (idx+0x38) min 0x3f;
     FUN_001657c0/00164dd0; soultree-internal-00168080 (obj, str-idx);
     FUN-00105fa0 (param_2+0x3c4->+0x354, child+8);
     else: per-param_2+0x3c8 array-walk (*pid==1): FUN-0033fd40 (str-part+0x38) +
     FUN-0036f6b0 (cmp); add to f+0x160 (not more than f+0x104);
     else-if f+0x3c4==f+0x30 count: FUN-00370160 (idx) min 0x103 + FUN_0036f788-compare +
     0x0036f6b0-check; add to f+0x160) */
void ToyBindParticles_00242ff0(int self, int p2) { /* toy-bind-particles */ }

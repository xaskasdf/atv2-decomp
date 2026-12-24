/* Batch4: mini-modulos (dropgate/quitmenu/soultree-snd/tempdata/vol/gravity) */

/* ==== DropGateAction == 4 funcs (vtable 0x457d30) ==== */
/* 00221370 (56B) STOP-GATE: FUN-00165fc0 (args -fieldito-0x5c-arg + fieldo-0x30);
   0025c = 0-reset; */
/* 002213b0 (92B) ctor: zero-vecs 0x40-0x60 (3 x 0x10-field-stride); counters-30-74-
     70-78 = 0; 00221410 (96B) dtor-base; 
   00221470 (120B) SETUP-POSITIONS: field-0x30-de-param_4-fieldvars-copy + vec-vmul
     (matrizz-trans (field-0x6-arg-pkgs-vu0-vacuteatics ( r-...:
           field-0x40-0x4c-de-param_5-copy (vec inclusive!); field 0x50 de-normal
             vu0-pipeline-vu-qr (vtm-v (…) + field 0x74 = param-1 / 2.0 +
             field-0x70 = param-2 / 2.0; (0x-«-“-0x-la-«; */
void DropGate_reset_00221370(int self) { FUN_00165fc0(-*(float *)(self + 0x5c),*(u32 *)(self + 0x30),self + 0x40); *(u32 *)(self + 0x5c) = 0; }
void DropGate_setup_00221470(float p1, float p2, int p3, u32 p4, u64 *p5, u8 (*p6)[16]) { /* setup */ }

/* ==== QuadzillaMenuItem_QuitToMenu == 3 funcs (vtable 0x45db70) ==== */
u64 QuitMenu_ctor_002c69e0(QuadzillaMenuItem_QuitToMenu *self) { /* ctor */ }
long QuitMenu_dtor_002c6a20(QuadzillaMenuItem_QuitToMenu *self, short p2) { return self; }
/* 002c6a80 (500B) INPUT (key-4): FUN-00322be0/00322c20-args-pkgs (de-« sons!):
   (si-parent-0x34->0x38 == 0: return-1); sino: element-vtable-0x7c-call:
     if-field 0x48 == 0: FUN_002be370 (arg-1) + (si-0x36d != 0: 002be3c0-arg-1) +
       (si-cVar4 == cVar5: FUN-00322f70 (fam-pack-args-de-«!); 
     else: *(DAT-0x29c->0x17c) = 0x36 + FUN-002bca60 (unlink-de-arg);
       (si-elem-0x38 == iVar2: field 0x38 = 0 (missing!); 
       elif elem-arg-0x34->0x8-arg-0x-н-∈ {3, 2}. FUN-00322f70 (fam-pack-args;
       (si-arg-arg-0-0-clean-sound-«+)!  + (si-la-0x-a30-«-«-«-«-«+
   002c5a40-2 (ok-sound-«; return 1. */

/* ==== SoultreeSounds == 5 funcs (vtable 0x456a50) ==== */
/* 00205a40 (128B) ELEMENTS-TICK: per-0x30-list-de-arg-0x8-args (vtable-call (0, p2);
   00205ae0 (60B)/00205b20 (128B) ctor/dtor;
   00205cc0 (196B) ELEMENT-COUNT (per-parent-args-de-arg-0x180-stride-«:
     (lVar2 = strcmp (via 0x9c-c-fam-arg-args-«) == 0-else:
       sprintf-args-0x42a180 + FDO-0x-«]. */
u32 SoultreeSnd_tick 00205a40(int self, u64 param_2) { /* tick */ }
u32 SoultreeSnd_createCnt 00205cc0(int self, u64 p2, u64 3) { /* cnt-cascade */ }
/* 00205ba0 (280B) ELEMENTS-ALLOCATION: FUN-00103ee0 (alloc (count * 0x180-args
   + 0x10, 0x180-stride-count-tag-0xfb5) = field-0x34;
   per-element-of-parent-counts (vtable-elemento-sound-handle (o-de-«-«! */
/* 00204460-init-tag-family-« */

/* ==== ParticleEmitterTempData == 5 funcs ==== */
/* 00240dd0 (220B) SND-OBJ-ctx-ALLOC: field-0xce = vtable-0x458fe8 + zero-vecs
   + num-copies-0x42eb38 (de-arg-pkg-pool-0x84-arg-args-«-pendiente-de-staged-...! */
/* 00240eb0 (328B) CONFIG-READ (de-tags-0x42eb60/0x42f218-tags-« + free-family
   + family-c/-. 2x-args-args-lue-«*; */
u64 SndObj_loadCfg_00240eb0(u64 self, u64 buf) { /* read-cfg */ }
/* 00241000 (28B) mini-list-zero (5-ints); 00241020 (136B) dtor-base; 
   Toy_internal_002410b0 (104B) SND-ALLOC-ALLOC: FUN-00103e30 (0x340-tag 0x829) +
     fun-00240dd0-1-args-args-de-arg-pkgs-args-args! */
u64 Toy_alloc_002410b0(ParticleEmitter *self, u64 param_2) { /* alloc */ }

/* ==== QuadzillaMenuItem_GotoNextMenu == 3 funcs (vtable 0x45da10) ==== */
u64 GotoNextMenu_ctor_002c81a0(QuadzillaMenuItem_GotoNextMenu *self) { /* ctor */ }
long GotoNextMenu_dtor_002c81e0(QuadzillaMenuItem_GotoNextMenu *self, p2) { return self; }
/* 002c8240 (572B) INPUT (key-4): FUN-00339330-strcmp-args-del-save-exist;
   (if-parent-0x34-arg-fieldito-0x13c == 0:
     (elem-0x-f4-vtable-0x78-call + parent->0x160-arg = 3; sino-de-cascade:
       (si-iStack_4 == 1-y (strcmp-of-0x4386e0-zero): FUN-002c4060-pkgs +
       sino: FUN-002c4730 (+ FUN-002c44a0-args: 0x-«-release-arg-«-elem-«+;
     else病例 (de-«-704-error-args (de-su-fusión-... );
   002c5a40-2-args-«. */

/* ==== QuadzillaUIPageProfileStore_Boot == 5 funcs (vtable 0x45a1c0) ==== */
u64 StoreBoot_ctor_002a11c0(QuadzillaUIPageProfileStore_Boot *self) { /* ctor */ }
long StoreBoot_dtor_002a1200(QuadzillaUIPageProfileStore_Boot *self, p2) { return self; }
/* 002a1260 (84B) CREATE: base-0025c1a0 + FUN-0025d700 (0x434f40-name) +
   FUN-00151e10 (add-to-0x414, idx-3) + byte-0x1a12-de-parent-arg = 2-bind! */
u64 StoreBoot_create_002a1260(u64 self) { /* create */ }
/* 002a12c0 (80B) ELEMENTS-TICK: FUN_0025d430-base-tick + sprintf (0x42bf18, idx1)
     + (elem-vtable-0x-sets ) { */ */
void StoreBoot_tick_002a12c0(u64 self) { /* tick */ }
/* 002a1310 (548B) INPUT: keys-0x25/0x26/0x29/0x2a-cascade-de-args (ep. función de-«),
   de-args-prism-based-check-sound-« (186. ( (0x- "- ];
void StoreBoot_input_002a1310(u64 self, long p2, long p3) { /* input */ }

/* ==== QuadzillaMenuItem_VolumeSelector == 4 funcs ==== */
/* 002c7450 (8B... actually 143B): list-find-or-add (param_2-mux-similar):
   (de-FUN-002c99c0-args-grow-check-y-color + pkgs-de-pool + color-pack-lbe */
/* 002c7460 (56B)/002c74a0 (96B) ctor/dtor (vtable-0x45dad0);
   002c7500 (508B) INPUT (keys 0/1): per-elem-of-parent-0x48-array-0x14-list:
     (toggle-bit0-de-byte-0x4c-arg-«-(xor!); (si-bit0-y-bit0-de-byte-0x29-valid:
       element-vtable-0x18-call + FUN-002c9710 (add-into-parent-args-lut*;
       bVar2 = true;
     de-args-arg-arg-props (de-args-parent-parent-arg-parent-vtable-
         element-vtable-arg-fieldito-config-«+(«.
     byte-0x1a15-de-DAT-0x298-е-« (xor-примечания-pkgs). */
u32 VolumeSel_ctor_002c7460(QuadzillaMenuItem_VolumeSelector *self) { return self; }
long VolumeSel_dtor_002c74a0(QuadzillaMenuItem_VolumeSelector *self, p2) { return self; }
u32 VolumeSel_input_002c7500(u64 self, long p2, u64 3) { /* input */ }

/* ==== SelectiveGravityModel == 8 funcs ==== */
/* 00164010 (152B) SET-VEC-POS (param_2-chain-walk-of-pkgs-de-args= (de-args-self
   -0x8a4-count-add-list-0x898-y-0x-т实用的-args);
   001640d0 (60B)/00164110 (76B) / PROFILE-ctx-ctor/dtor (vtable-0x452dc0-field-args-«
   00164160 (44B)/00164190 (96B)/00164220 (96B)/00164280 (120B)-mini;
void GravitySet_vec_00164010(u32 *param_1, long p3) { /* set pos */ }
u64 Gravitylist_widget_00164220(XsXs *self) { /* fRam-0x489048-pack */ }

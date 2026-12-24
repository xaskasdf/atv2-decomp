/* Batch7: fastmath + RetrieveTweak (+sunflare) */

/* ==== fastmath == 12 funcs ==== */
/* 001a9ed0 (344B) MINMAX-OF-POINTS: (param_3-floats-pkg-count: 2-scan-pipelined
   min/max x2 + FUN-001a9890 (pack-of-arg-pairs-per-corners. */
void FMathMinMax_001a9ed0(u32 *dst, float *pts, int cnt) { /* bbb */ }
/* 001aa030 (240B) POINT-IN-QUAD (dot-product-de-edges-de-4-args-check: 0/1! */
u32 FMath_pointInQuad_001aa030(int self, u64 param_2) { /* in-quad */ }
/* 001aa120 (716B) QUAD-WINDING-FIX: cross-products-de-edges (3-perchecks) swap-de-
     ranges-de-args (?-change!); */
void FMath_quadWinding_001aa120(float *quad) { /* winding */ }
/* 001aa3f0 (112B) CAM-CONSTRUCTOR (vtable-0x4543b0): (0x4-0xc-0x10-args-«-+
   de-0x42a00000 (80.0f-x 0x0x-args-lux (the-арг-args-de-« (de-cgp!); */
u64 FMathCam_ctor_001aa3f0(u64 self) { /* per-elem-cv-cam-library-check */ }
/* 001aa460 (96B) dtor-base; 001aa4c0 (40B) CMD-STORE (de-arg-haz-pkgs-args-de-args:
     (0x4-0x-arg-param_2-pkg: (field-0x-0x-arg-“-0x-“+; */
long FMathCam_dtor_001aa460(long self, short freeFlag) { /* dtor */ }
void FMathCam_cmdStore_001aa4c0(u32 p1, float p2, int p3, u32 p4) { /* cmd-store */ }
/* 001aa4f0 (564B) SHAPE-TUNE (per-de-bits-cascade-de-arg-bits-check {
   (de-arg-0x254-fam-pkg-«-fun-«-«-arg-«-a-«-” args-"; */
void FMathCam_shapeTune_001aa4f0(float p1, u64 p2, u64 p3, long p4, ...p6) { /* tune */ }
/* 001aa850 (768B) MOVE-CREATOR (con-args-de-camarg-pack-of-args-de-«-«!): */
void FMathCam_moves_001aa850(u32 *dst, u64 p2, u64 *p3, u8 (*p4)[16]) { /* move-calc */ }
/* 001aafe0 (120B) sin-LUT-lookup (de-0x498930-lut-args-de-iRam-arg) */
float FMath_sinLut_001aafe0(float param_1) { /* sin-lut */ }
/* 001aab50 (356B) LUT-BUILD-SIN-DEGREES (alloc-de-DAT-0x5138-count-x-fun-db-arg-«);
u32 FMath_lutBuildSin_001aab50(void) { /* build-lut */ }
/* 001aacc0 (392B) LUT-BUILD-COS-SIN (de-0x498930-args-x-«-«-6.2831855-args-base! */
u32 FMath_lutBuildCosSin_001aacc0(void) { /* build-lut-2 */ }
/* 001aae50 (388B) LUT-FAMILY-BUILD (loops-de-0x-675-args (de-pkgs-of-«-args-args; */
u32 FMath_lutBuildFam_001aae50(void) { /* lut-family */ }

/* ==== RetrieveTweak == 12 funcs (+ sunflare-0x20db80/0x20dcd0) ==== */
/* 0020db20 (96B)/0020dc70 (96B) dtors (vtables-0x4573d0/0x45e4d0-base-001585a0); */
long Rtw_dtor_0020db20(long self, short freeFlag) { /* dtor-A */ }
long Rtw_dtorB_0020dc70(long self, short freeFlag) { /* dtor-B */ }
/* 0020e010 (640B) CAMERA-MATRIX-PKG (args-pkgs-de-«-«-args-cam-config!): */
void Rtw_camMatrix_0020e010(int self) { /* matrix-pkgs */ }
/* 0020e290 (192B) VERT-SETUP (de-fields-0x44-0x48-args-«-«-«-«0-0-0x1x */
void Rtw_vertSetup_0020e290(int self, u32 *p2, u32 *p3, int p4) { /* vert-pkgs */ }
/* 0020e350 (8B) SET-FIELD-0x60-args; 0020e360 (64B) DOF-CALC (de-dist (x-320/y-224);*/
void Rtw_setFieldX_0020e350(int self, u32 p2) { /* 0x60-arg */ }
float Rtw_dofCalc_0020e360(float p1, float p2) { /* dof-float */ }
/* 0020e3a0 (612B) GATE-GET-STATUS: fresh-init-de-iRam-0x4a7528-args);
   FUN-0016eea0-per-parent-args-pkgs (de-camps-«-args-arg-cfg-args)-(de-3-c-fieldo (
   c-g-c-field-0x-«-de-c- la-«-‘x-.
u64 Rtw_gateStatus_0020e3a0(u64 self) { /* gate-fam-pack */ }
/* 0020e610 (344B) RENDER-SPLAT (fun-FDB-002cf8-family-args + fun (de- («;

   (if-bit-de-args-«- “-«: (fun-de-arg-0x-«- cit-regis-fam-c Vega-”), (';
u64 Rtw_renderSplat_0020e610(u64 self) { /* render-splat */ }
/* 0020e780 (48B) release-lut-parent (via-FUN-001d28f0-y-«-sub-«- (0x-argument)-" /
u32 ReleaseLutTable_0020e780(void) { /* release-lut */ }
/* 0020e7b0 (240B) LOAD-STRINGS (de-FUN-00141ca0-args + de-0x42b578-tag + length-checks;
u32 Rtw_LoadStrings_0020e7b0(u64 p1, u64 p2, u64 p3) { /* load-strings */ }

/* ==== sunflare == 2 funcs ==== */
/* 0020db80 (228B) SUNFLARE-dtor (vtable-0x457350: release-fields-de-«- Free-args-;
long Sunflare_dtor_0020db80(RetrieveTweak *self, short freeFlag) { /* dtor */ }
/* 0020dcd0 (820B) CREATE (per-args-de-arg-family-args-of-arg-« - «:
   fields-«-arg-pkgs (si-field-arg-„-“ "-с. (funcfg « pack-“-«-args-«-... */
u64 Sunflare_setup_0020dcd0(u32 p1, u32 p2, u64 p3, ... p9-«) { /* setup */ }

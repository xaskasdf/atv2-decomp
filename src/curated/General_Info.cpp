/* General_Info - 12 funcs (general walk and info-sound tick for a static obj)
 * globals: DAT_00404818 (cfg+0x120 main-check, +0x7c8 gate), DAT_00404ec0/
 *     0x00404f30/0x00404f38 (bank-check scale), piRam00489038 (scene-root+0x38
 *     count +0x48 map), iRam00499038 (+0xc fan-id table), DAT_00408398 (+0x1c),
 *     fRam00497ad8-0xae8 (bank-check), fRam00497630/0x497650 (fan-scale)
 *     cGpffff834c (lazy-init uRam00497b40)
 * helpers: FUN_00106240/001064b0 (base-tick), FUN_001c02d0 (map-fetch),
 *     FUN_00165af0/001662f0 (node-offset), FUN_001657c0 (set-node),
 *     FUN_0036e7a0 (rand), FUN-00103e70 free
 * vtable: 0x453fd0 (generic-tick-obj)
 */

/* 00199bf0 (220B) Tick-up (lazy-init; fan map (scene-root +0x38+0x48); walk
     obj+0x124 arr by-fan: if map-zero: obj+0x128 = 0 else obj+0x128 = 1; fan-
     node offset = map-table (0x1c-offset); FUN-001c02d0 (var-fetch); obj+0x240
     = fan-fan-table (0xdc-id)); FUN-00106240 base) */
void General_Info::TickUp(u64 self) { }
/* 00199cd0 (676B) Sound-tick (bank-check (DAT-00404f30); walk obj+0x48 fans
     stride 0x50: fan-x/z-uv-in-bounds-range (obj+0xcc); bank-check fRam-
     00497ad8 -> sum fan-noise; obj+0x54 fan-bank-check (fRam-00497ae0 * noise
     -byte); if bank-check and f-noise == 0: param-2[1] = 0; else vptr+0x7c
     fetch (0x38); if bank zero: f=0x38 else f = fan-cache; f=(+sum+noise)*0.
     00024414062 + f-cache; param-2[1] = arg-4 != 0 or f > fRam-00497ae8-thresh
     else f) */
void General_Info::SoundTick(int p1, float *p2, u64 p3, long p4) { }
/* 00199f80 (696B) Ambient-write (walk obj+0x48 fans stride 0x50: fan-x/z uv-
     in-bounds; bank-check weight = DAT-00404f38 * (0..1)-clamp param-1; scale
     noise-byte + floor; write uv quad-weight (fVar12/13/14) to short-pan-
     tables within +0x40-0xb0) */
void General_Info::AmbientWrite(float p1, int fan, u64 *p3) { }
/* 0019a240 (180B) SetBankCheck (obj+0xe0 = p2; if obj+0x34 bank: fetch fan-bank
     (0x10-sz) -> f+0x54; FUN-0016bdc0 -> f+0x238 stride; f+200 = bank*8/stride;
     f+0xd8 = f+200 / fRam-00497650; vptr+0x4c base) */
void General_Info::SetBank(int p1, int p2) { }
/* 0019a300 (76B) TickCheck (cfg +0x120 == 0: if DAT-00404f30 == 0 FUN-001064b0
     else return 1; else return 1) */
u64 General_Info::TickCheck() { }
/* 0019a360 (8B) Identity (return param-1) */
u64 General_Info::Identity(u64 p1) { }
/* 0019a370 (68B) Dtor-lite (free-arg; return arg-1) */
long General_Info::DtorLite(long p1, short p2) { }
/* 0019a3c0 (84B) Fan-on-off (arg-4 != 0: fan vptr+0x88/0x80/0x20 base-mode) */
void General_Info::FanOnOff(u64 p1, u64 p2, u64 fan, long p4) { }
/* 0019a420 (68B) Fan-anim (arg-4 != 0: fan vptr+0x84/0x18 anim-mode) */
void General_Info::FanAnim(u64 p1, u64 p2, u64 fan, long p4) { }
/* 0019a470 (400B) BaseObj-ctor (FUN-00105b30 base; vtable 0x453fd0 at obj+8;
     VU0-zero sqc2 f+30/40/60/210; f+0x3c/0x4c/0x5c/0x6c = 1.0; f+0x17c =
     0x457a0000; f+0x180 = 0x40c00000; f+0x184 = 1.0; f+0x188 = 0x41200000;
     f+0x1a0-valid flags; f+0x1a4/0x198-0x1bc + 0x1dc-0x1fc = 0 / -1 wires;
     f+0x1d8 mask bits; f+0x1c8 = 0) */
u64 General_Info::BaseObjCtor(u64 self) { }
/* 0019a600 (120B) BaseObj-dtor (vtable; if obj+0x1c8: FUN-00103f20 release;
     FUN-00105c10 base; free-arg) */
long General_Info::BaseObjDtor(short free) { }
/* 0019a680 (1132B) BaseObj-FanTick (cfg-120 check; obj-filter flags 0x1d8 bit-
     2 set: clone f+0x30-48 to f+0x40-4c; else: fan +0x74 model: obj clone +
     FUN-00165af0 / FUN-001662f0 node-offset dir (+0x50 vec); fan-clock (f+
     0x1e0 timer track-bit1; 0x1dc mode 1..3 streams: state f+0x1e8 clock /
     f+0x1a0 f+0x1ec-f+0x1f0 rand-init (0x500+0x1f8 range) + vptr+0x84/0x80
     anim-calls; f+0x1d8 bit-mask keep-in-pause-track (0x1dc == 1 bit0-gate-next
     vptr+0x84); bit1+bit0 anim-blend; obj-clone (0x30-4c); f+0x1a0 t+=dt)) */
u64 General_Info::FanTick(float dt, u64 fan) { }

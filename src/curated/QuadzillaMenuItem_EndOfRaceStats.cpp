/* QuadzillaMenuItem_EndOfRaceStats - 5 funcs (stats-table + name-entry item)
 * mem-tags: 0x4386e8/.../0x4386f0
 * helpers: FUN_002184b0/002184e0/002185e0 (Cont-stub), FUN_001039d0 (mem-init),
 *     FUN_003313b0 (pool-id-arg), FUN_00331f50/003321f0/00333360 (hangar-window),
 *     FUN_0036f6b0/0036fb98/00370160 (stat-copy), FUN_002deb30 (one-word fetch),
 *     FUN_002c8bd0 (launch-key-arg), FUN_002bcaa0/002bca60 (dialog),
 *     FUN_002c5880/002c5980/002c5a40 (base), FUN_00103e70/00103f20 free
 * vtables: 0x45d9f0 (constructor), 0x45d9d0 (alt-ctor)
 */

/* 002c8480 (64B) ctor (FUN_002c5880 base; vtable 0x45d9f0 at item+0x2c;
     item+0x48 = 0; item+0x4c = 1) */
QuadzillaMenuItem_EndOfRaceStats::QuadzillaMenuItem_EndOfRaceStats() { }
/* 002c84c0 (96B) dtor-primary (vtable 0x45d9f0; FUN_002c5980 base) */
long QuadzillaMenuItem_EndOfRaceStats::~(short free) { }
/* 002c8530 (148B) ctor-alt (FUN_002c5880 base; vtable 0x45d9d0 at item+0x2c;
     item +0x48-0x4f zeroed-by-bit (8 bytes), then item+0x48-0x50 cleared;
     item+0x54/0x58 = 0) */
QuadzillaMenuItem_EndOfRaceStats_alt::ctor(u64 self) { }
/* 002c85d0 (96B) dtor-alt (vtable 0x45d9d0; FUN_002c5980 base) */
long QuadzillaMenuItem_EndOfRaceStats_alt::~(short free) { }
/* 002c8630 (1428B) Advance/Select (obj+0x16 index, obj+0x12 name;
     key-4: FUN-1039d0 (auStack_8, 3, 0x4386e8, index); FUN-003313b0 -> pool
     hangar FUN-00331f50 (event-screen+0x560, pool, name, item+0x54-suffix trunc-
     8); walk 4-event +0x554 presence flags count until pool-arg; FUN-1039d0
     (auStack_18, 9, 0x4386f0, count+1); FUN-0036f6b0 (if empty: trunc-8 +
     FUN-00370160 + null); walk slots event-screen+0x544 to find hangar-slot; if
     all filled: release-sound (FUN-002bca60 on obj+0xd dialog); dialog vptr+
     0x78 / 0x128 (mgr, 0); return 1; FUN-002c8bd0 + FUN-002deb30 slot-args +
     FUN-002bcaa0 + FUN-00333360 +%c-count; walk hangar rows: child vptr+0x1c
     (row-mode); FUN-1039d0 + parent vptr+0x84 activate;
     key-1/0: walk item +0x48 name-array (char add-tailed per-suffix +0x15/0x16
     step by 1); vptr+0x1c (0, item+0x12) + FUN-002c5a40;
     key-3/2: walk item +0x48 char +/-1 wrap ('0'..'9'..'A'..'Z' 0x5a/0x41/0x39/
     0x30); vptr+0x1c (0, item+0x12) + FUN-002c5a40) */
u32 QuadzillaMenuItem_EndOfRaceStats::Advance(u64 self, long mode, u64 p3) { }

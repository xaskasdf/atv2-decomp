/* InstanceData - 14 funcs (named-instance registry (0x108-stride rows) + holder)
 * globals: iRam004a2568 (singleton registry)
 * mem-tags: 0x4260d8/0x37/0x4b, 0x4260e8/0x4260f0/0x4260f8, 0x425ff0/0x109,
 *     0x1d4c30 (vtable-pool)
 * fields (registry): f+0 arr, +4 cap, +8 base-cap, +0xc count, +0x10 pad-obj,
 *     +0x114 pad-id, +0x11c name-count (rows stride 0x108: +0x104 id + str head)
 * vtables: 0x455450 (row-holder), 0x4553d0 (InstanceData)
 * helpers: FUN-00103ee0/00103f20/00103df0/00103e70/001039d0 (alloc/free), FUN_
 *     0034cfc0 (vtable-pool release), FUN-00105b30/00105c10 (PhysicsResponse),
 *     FUN-0036fa00/0036f788/0036fb98 (strings), FUN-00181c00/001806c0/00181ac0
 *     (stream), FUN-0036f8b8 (cmp)
 */

/* 001d3270 (100B) DynamicArray_internal_001d3270 Ctor (f+4 = arg-2 cap; f+8 =
     arg-3 base; f+0xc = 0; f+0 = alloc cap * 0x108 (0x4260d8/0x37) or 0) */
u64 InstanceData_ArrCtor_001d3270(u64 self, u32 p2, u32 p3) { }
/* 001d33b0 (960B) DynamicArray_internal_001d33b0 Resize (arg-2 < 1: 0; clamp f+
     0xc; alloc new (arg-2 * 0x108, 0x4b); unrolled row-copy min(count, arg-2)
     (0x104-tail per row); fill new-rows from f+0x10 pad-obj (row +0x104 = f+0x114
     pad-id); release old (FUN-00103f20); f+4 = arg-2; return 1) */
u32 InstanceData_ArrResize_001d33b0(int *self, int p2) { }
/* 001d30d0 (64B) Ctor (ArrCtor (10, 100000); iRam004a2568 = self; f+0x11c = 0) */
u64 InstanceData::InstanceData_001d30d0(u64 self) { }
/* 001d3110 (92B) dtor (uRam004a2568 = 0; FUN-001d32e0 (release, -1); free-arg) */
long InstanceData::InstanceDataDelThis_001d3110(long self, short free) { }
/* 001d3170 (104B) AddNamed (row = FetchSlot (f+0x11c): row+0x104 = arg-3 id;
     row = FetchSlot: FUN-0036fa00 (row-str, arg-2 name); f+0x11c++) */
void InstanceData_AddNamed_001d3170(u64 self, u64 p2, u32 p3) { }
/* 001d31e0 (132B) FindByName (walk f+0x11c rows: FUN-0036f8b8 (row-str == arg-2):
     miss -> row+0x104 id; walk-out -> 0) */
u32 InstanceData_FindByName_001d31e0(u64 self, u64 p2) { }
/* 001d32e0 (96B) dtor-arr (if f+0: FUN-00103f20 (arr); free-arg) */
long InstanceData_ArrDtor_001d32e0(long self, short free) { }
/* 001d3340 (112B) FetchSlot (if idx >= f+4 cap: Resize ((idx + 1) * 2); if f+0xc
     < idx + 1: f+0xc = idx + 1; return f+0 + idx * 0x108) */
int InstanceData_FetchSlot_001d3340(int *self, int p2) { }
/* 001d3770 (28B) Row-ctor (vtable 0x455450 at obj+0; obj+4/8 = 0) */
u64 InstanceData_Row_001d3770(u64 self) { }
/* 001d3790 (112B) Row-dtor (vtable 0x455450; obj+8 (FUN-0034cfc0 pool-release,
     0x1d4c30); free-arg) */
long InstanceData_RowDtor_001d3790(long self, short free) { }
/* 001d3800 (56B) ctor (FUN-00105b30 base; vtable 0x4553d0 at obj+8; f+0x30 = 0) */
InstanceData::InstanceData() { }
/* 001d3840 (156B) dtor (vtable; if f+0x30: FUN-0034cfc0 (child+8, 0x1d4c30) +
     child vptr+8 (1); FUN-00105c10 base; free-arg) */
long InstanceData::~InstanceData(short free) { }
/* 001d38e0 (344B) Load (path-build (s_geometry prefix + arg-2 + ext 0x4260f0);
     FUN-00181c00 (stream-open 0x4260f8): fail -> 0; read 2 x 4-byte headers; vptr+
     0x74 (f+8-obj, stream); FUN-00181ac0 (close); return self) */
u64 InstanceData::Load(u64 self, u64 p2) { }
/* 001d3030 (160B) TextureMapStringTable_internal_001d3030 TrimEmpty (walk arr
     rows backwards (f+0x10 count, stride 0x10): stop if row+0xc or row+4 set;
     else release key (FUN-00103df0, 0x425ff0/0x109) + count--) */
void TextureMapStringTable_internal_001d3030(int self) { }

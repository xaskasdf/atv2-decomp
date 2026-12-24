/* QuadzillaMenuItem_VolumeSelector - 4 funcs (volume toggle-item container)
 * helpers: ContainerList_internal_002c99c0/002c96b0/002c9710 (ContainerList
 *     helpers), FUN_002c5880/002c5980/002c5a40 (base), FUN_00103e70 free
 * vtable: 0x45dad0 (sizes item-arr f+0x48 count/0x50 ptr/0x54 start/0x58 cap/0x28)
 * seeds: 0x1a15 (event-screen slot per-item bit)
 */

/* 002c7450 (8B) item-add (f+0x48 count-arr walk: skip dup param-2; grow at
     (base+count)*4 <- param-2; count++) */
u32 QuadzillaMenuItem_VolumeSelector_add_002c7450(int self, int p2) { }
/* 002c7460 (56B) ctor (FUN_002c5880 base; vtable 0x45dad0 at item+0x2c;
     item+0x48 = 0) */
QuadzillaMenuItem_VolumeSelector::QuadzillaMenuItem_VolumeSelector() { }
/* 002c74a0 (96B) dtor (vtable; FUN_002c5980 base) */
long QuadzillaMenuItem_VolumeSelector::~QuadzillaMenuItem_VolumeSelector(short free) { }
/* 002c7500 (508B) Advance/Select (key-0 or 1; walk item arr f+0x48 (via FUN-
     002c96b0); toggle-child +0x4c bit0; if set and child+0x29 bit0: child vptr+
     0x18 (0x200?) + FUN-002c9710 add-sound (mgr+0xc0 -> +0x38); if any-toggled:
     scan mgr+0xd8 -> +0xa0..0xa4 (list of widgets: walk short entries; first
     +0x38 == 1 -> widget+0x48 = 1; break); sync event-screen +0x1a15 with
     first-item-toggle and f+0x28 masks; FUN_002c5a40 base) */
u32 QuadzillaMenuItem_VolumeSelector::Advance(u64 self, long mode, u64 p3) { }

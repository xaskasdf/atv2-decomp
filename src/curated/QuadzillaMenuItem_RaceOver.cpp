/* QuadzillaMenuItem_RaceOver.cpp — RaceOverMenuControl + PositionOverlaySelector (batch) */
#include "types.h"

/* RaceOverMenuControl (vtable 0x45da30):
   002c8060/2c80a0 = ctor/dtor;
   002c8100 (156B) - SELECT btn 4: si owner->0x38 != 0:
     vtable+0x7c (begin race-over); vtable+0x78 (138, self, owner-88) = trigger;
     cleanup common (002c5a40). */
u64 RaceOver_ctor_002c8060(u64 self) { /* vtable 0x45da30 */ }
void RaceOver_dtor_002c80a0(long self, short f) { /* dtor */ }
u32 RaceOver_select_002c8100(u64 self, long btn, u64 param3) { /* select race-over */ }

/* PositionOverlaySelector (vtable 0x45da90):
   002c7b60/2c7ba0 = ctor/dtor;
   002c7c00 (144B) - SELECT btn 4: self->field_34->0x104 = 1 (toggle);
     vtable+0x78 del (g_game+0x29c->c0->e0 = overlay slot) = invoke;
     cleanup common. = SHOW/HIDE POSITION OVERLAY. */
u64 PosOverlay_ctor_002c7b60(u64 self) { /* vtable 0x45da90 */ }
void PosOverlay_dtor_002c7ba0(long self, short f) { /* dtor */ }
u32 PosOverlay_select_002c7c00(u64 self, long btn, u64 param3) { /* select overlay */ }

/* Custom-D (vtable 0x45da70): 002c7c90 = ctor wrapper (mismo shape). */
u64 CustomD_ctor_002c7c90(u64 self) { /* vtable 0x45da70 */ }

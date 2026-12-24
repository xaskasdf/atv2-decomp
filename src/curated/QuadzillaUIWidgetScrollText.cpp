/* QuadzillaUIWidgetScrollText.cpp — parte 1 (el texto-scroll del HUD) */
#include "types.h"

/* 002b05a0 (136B+switch) - SCTOLL-TEXT WIDGET CTOR (vtable 0x45d480):
   base 00234ed0; 3 quads cero (0x70/0x80/0x90);
   defaults: 0x2c0 = 0.95f (0x3f733333), 0x2c4 = 2, 0x2c8 = 0.07f (0x3d75c28f);
   7 strings STATIC por slot (0x2cc + i*0x40, con los 6 textos default de la
   tabla 0x4371XX): ¡los 7 strings del scroll!
   0x48c = 1 (slot-i), 490 = self + slot*0x40 + 0x2cc (buffer),
   0x494 = 5 (defaults chars), 0x4bc = -1 (en el resto de los 4c0..4bc);
   fields de opacidad (0x490/49c/4a0-4ac = 0). */
u64 ScrollText_ctor_002b05a0(QuadzillaUIWidgetScrollText *this)
{
    FUN_00234ed0(this);
    this->vtable = &PTR_PTR_0045d480;
    zero16(this + 0x70); zero16(this + 0x80); zero16(this + 0x90);
    this->field_2b4 = 0; this->field_4c4 = 0;
    this->field_70 = 1.0f; this->field_74 = 1.0f;
    this->field_78 = 1.0f; this->field_7c = 1.0f;
    this->field_80 = 0; this->field_84 = 0; this->field_88 = 0;
    this->field_8c = 1.0f;
    this->field_90 = 0; this->field_94 = 0; this->field_98 = 0;
    this->field_9c = 1.0f;
    this->field_2a4 = 0; this->field_2ac = 0; this->field_2a8 = 0;
    this->field_4c0 = 0;
    *(u32 *)(this + 700) = 0;
    this->field_2c0 = 0.95f; this->field_2c4 = 2; this->field_2c8 = 0.07f;
    for (int i = 0; i < 7; i++) {
        u64 strAddr;
        switch (i) {
        case 1: strAddr = 0x437108; break;
        case 2: strAddr = 0x437110; break;
        case 3: strAddr = 0x437118; break;
        case 4: strAddr = 0x437120; break;
        case 6: strAddr = 0x437128; break;
        default: strAddr = 0x437130; break;
        }
        u32 len = strlen(strAddr);
        if (len > 0x3f) len = 0x3f;
        strncpy(this + i * 0x40 + 0x2cc, strAddr, len);
        *(u8 *)((int)len + i * 0x40 + this + 0x2cc) = 0;
    }
    this->field_48c = 1;
    this->field_490 = self + *(int *)(self + 0x48c) * 0x40 + 0x2cc;
    this->field_494 = 5;
    this->field_498 = 0; this->field_49c = 0; this->field_4a0 = 0;
    this->field_4a4 = 0; this->field_4a8 = 0; this->field_4ac = 0;
    this->field_4bc = -1;
    this->field_4c0 = 0; this->field_4b8 = 0; this->field_4b4 = 0; this->field_4b0 = 0;
    return this;
}

/* 002b0a00 (104B) - dtor (vtable + QuadzillaUIWidgets-002b0a70 + 00234f50). */
/* 002b0bd0 (44B) - reset del base (002b18a0 con 00106b20). */
/* 002b1210 (56B) - STRING GETTER: si (4b4[idx] == 0): 0x2b4 (default),
   sino: 4a0-array[idx - 1]. */
/* 002b18a0 (340B) - ENTRY: occluder settings; si 2b4 != 0: vtable+0x1c
   (thec visible anim-reset) ... */

/* ====== parte 2: scroll-motor (el tick del texto animado!) ====== */

/* 002b1b90 (452B) - REPOSITION de los targets del scroll:
   por cada target (4bc count): FUN_0013d7a0 (refresh) + 00168120 (step);
   FUN_001668b0 (track-link); vector lookups (001662f0/00165af0/001657c0)
   = pose de cada uno (offset de 4b8[i] + delta del target poseTrack);
   reset-quats si 4b0[i] == 0 (via 00165420/00164dd0 mode 1). */
/* 002b1d70 (152B) - NEED-SCROLL check (el 0.95 threshold de 2c0). */
/* 002b1e10 (248B) - SET-SLOT (0x48c y 490-buffer, con types 6/1/default y
   los resets de 494/498 timing). */

/* 002b1f10 (876B) - SCROLL-TICK (el typing del texto!):
   guard de 0x2a8 (pause mode);
   waiting-mode: si (0x498 == 0 o 0x49c <= 0x498): waiting-tick;
   else: 0x49c++ + sprintf (0x437260, nombre, idx) = SET NEXT CHAR (typing!);
   on-change flag: sprintf (0x437160) reset;
   si CHANGED: FUN_001cb030 (string-list lookup) + FUN_0013eb50 (tone-manager);
   asign 4c4 target; si ok: 0013ec20/0013ea60 (pose refresh); pose->0x34 = 0;
   busca '_' en el string; sprintf "%s_name" (0x437270);
   por targets (4bc): sprintf de (0x436c20) con (4ac) = target-name;
   lookup + tone-manager + pose 0x34 = 0;
   typing-done: 0x4c0 += 1.
   (¡el TYPE-EFFECT del scroll-text del HUD, paso a paso!) */
void ScrollText_tick_002b1f10(int self) { /* tick typing-scroll */ }

/* 002b2280 (456B) - SET-BY-INDEX slot popup (los target-slots sub-configs). */
void ScrollText_setupSlot_002b2280(u64 self, int slot) { /* set-up-slot */ }

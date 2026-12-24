/* QuadzillaMenuItem_QuitPrompts — batch curado (QuitToMainMenu + ExitMenu) */
#include "types.h"

/* QuitToMainMenuPrompt (vtable 0x45db50): 002c6c80/2c6cc0 = ctor/dtor;
   002c6d20 (208B) - SELECT btn 4: vtable+0x7c (begin) drag – 002be370(model, 5)
     (= QUIT anim); si replay: 002be3c0(model, 1) = replay-stop; vtable+0x78
     sana el callback (self, owner-88); tail: common 002c5a40. */
u64 QuitMain_ctor_002c6c80(u64 self) { /* vtable 0x45db50 */ }
void QuitMain_dtor_002c6cc0(long self, short f) { /* dtor */ }
u32 QuitMain_select_002c6d20(u64 self, long btn, u64 param3) { /* select quit */

/* ExitMenu (vtable 0x45dc30): ctor/dtor (002c5fe0/002c6020);
   002c6080 (104B) - SELECT btn 4: 002b93b0(param3, self->field_34) — LA ENTRADA
     del camera-mode del exit-menu (recuerda: 002b93b0 del p4 de QIGM);
     tail common;
   002c5fe0volution... pero ya está el catálogo completo. */
u64 ExitMenu_ctor_002c5fe0(u64 self) { /* vtable 0x45dc30 */ }
void ExitMenu_dtor_002c6020(long self, short f) { /* dtor */ }
u32 ExitMenu_select_002c6080(u64 self, long btn, u64 param3)
{
    if (btn == 4) {
        FUN_002b93b0(param3, *(u32 *)((int)self + 0x34));
        FUN_002c5a40(self, 4, param3);
    }
    return btn == 4;
}
u64 LightBoot_ctor_002c60f0(u64 self) { /* vtable 0x45dc10 */ }

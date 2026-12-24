/* QuadzillaUIPageProfileView_Am.cpp — batch de las 5 views-clone (mismo shape que Champ) */
#include "types.h"

/* Estructura idéntica a ProfileView_Champ (4 funcs cada una):
   ctor (recurso), dtor, setup (002f58d0/002f59f0/002960d0), nav (0x23/0x24).
   Solo cambian vtable y resource-id:
   MODE            VTABLE      RESOURCE
   AmEnduro        0x0045b0c0  0x00434da8   (dirs 0x002989b0-aa0)
   ProNats         0x0045b1c0  0x00434d98   (dirs 0x00298780-870)
   AmSx            0x0045aec0  0x00434dd8   (dirs 0x00298e10-f00)
   AmNats          0x0045b2c0  0x00434d88   (dirs 0x00298550-640)
   ProEnduro       0x0045afc0  0x00434dc0   (dirs 0x00298be0-cd0)
   (Y ProStunt ya curada con su propio gen de 37 fns — vtable 0x45b4c0/
    resource 0x434d30). */
u64 PVAmEnduro_ctor_002989b0(int self) { /* clone de Champ */ }
void PVAmEnduro_dtor_00298a00(long self, short f) { /* dtor */ }
void PVAmEnduro_setup_00298a60(u64 self) { /* setup */ }
void PVAmEnduro_nav_00298aa0(u64 self, long btn, long p3) { /* nav */ }
uo64 PVProNats_ctor_00298780(int self) { /* clone */ }
void PVProNats_dtor_002987d0(long self, short f) { /* dtor */ }
void PVProNats_setup_00298830(u64 self) { /* setup */ }
void PVProNats_nav_00298870(u64 self, long btn, long p3) { /* nav */ }
u64 PVAmSx_ctor_00298e10(int self) { /* clone */ }
void PVAmSx_dtor_00298e60(long self, short f) { /* dtor */ }
void PVAmSx_setup_00298ec0(u64 self) { /* setup */ }
void PVAmSx_nav_00298f00(u64 self, long btn, long p3) { /* nav */ }
u64 PVAmNats_ctor_00298550(int self) { /* clone */ }
void PVAmNats_dtor_002985a0(long self, short f) { /* dtor */ }
void PVAmNats_setup_00298600(u64 self) { /* setup */ }
void PVAmNats_nav_00298640(u64 self, long btn, long p3) { /* nav */ }
u64 PVProEnduro_ctor_00298be0(int self) { /* clone */ }
void PVProEnduro_dtor_00298c30(long self, short f) { /* dtor */ }
void PVProEnduro_setup_00298c90(u64 self) { /* setup */ }
void PVProEnduro_nav_00298cd0(u64 self, long btn, long p3) { /* nav */ }

/* EndOfRaceStats (Resultados de carrera — 5 funcs):
   002c8480/002c84c0 (ctor/dtor, vtable 0x45d9f0: +0x48 = 0, +0x4c = 1);
   002c8530 (148B): la variante "2-page" con vtable 0x45d9d0 y array 8-bytes
   por row (0x48..0x4b x N slots el stats del finish);
   el select del stats-lib en pantalla de race-over. */
u64 EOR_ctor_002c8480(u64 self) { /* vtable 0x45d9f0 */ }
void EOR_dtor_002c84c0(long self, short f) { /* dtor */ }
u64 EOR_ctorPage2_002c8530(u64 self) { /* vtable 0x45d9d0 page-2 variant */ }

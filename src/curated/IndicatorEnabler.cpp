/* IndicatorEnabler.cpp + ParticleGroupController — batch curado */
#include "types.h"

/* 0020e8a0 (160B) - SET del indicator-pair: por 2 targets (param_2+0xc*idx):
   si el byte 0x29 & 1 clear: (target->0xc = 0) y set con g_game->0x234;
   sino: FUN_001bdb60(target, idx) = refresh del target; */
/* 0020e940 (64B) - INDICATOR A ctor (vtable 0x457720): +0x30 = 1.0. */
/* 0020e980 (96B) - dtor (base). */
/* 0020e9e0/9f0 (8/40B) - setters del level (0x30 = param, y si > 0: refresh). */
/* 0020ea70 (84B) - INDICATOR B ctor (vtable 0x4576a0):
   +0x34 = ContainerList(00218340 + 00218370-init(1, 8)) = 8-element-list. */
/* 0020ead0 (116B) - dtor-B (free 3c + base). */
/* 0020eb50/60 (8/44B) - setter/selector por index de la list B. */
/* 0020ec20 (120B) - flush-all de la list B (vtable +0x84 y +0x18 por entry). */

/* 0020eca0 (188B) - PARTICLE GROUP CONTROLLER ctor (vtable 0x457620):
   +0x30 = base-container init (00218190) + list (002181c0 con 100, 0x19 = 25 items!);
   +0x54 = param_2 (owner-id);
   +0x58/5c = 0.2f (spawn-rate defaults); +0x44/48 = 0, +0x4c = -1, +0x50 = 0. */
u64 ParticleGroupCtl_ctor_0020eca0(ParticleGroupController *this, u32 param_2)
{
    FUN_00105b30(this);
    this->vtable = &PTR_PTR_00457620;
    FUN_00218190(this + 0x30);
    this->field_54 = param_2;
    this->field_58 = 0.2f;  this->field_5c = 0.2f;
    this->field_60 = 0;
    this->field_68 = 0;
    *(u32 *)(this + 100) = 0;
    ContainerList_internal_002181c0(this + 0x30, 100, 0x19);
    this->field_44 = 0; this->field_48 = 0;
    this->field_4c = -1; this->field_50 = 0;
    return this;
}

/* QuadzillaMenuItem_OverlaySelector.cpp — curated reconstruction
 * Addresses: ctor 0x002c7700, dtor 0x002c7740, action 0x002c77a0 (956B)
 * Semantics verified against byte-exact wrappers (oracle).
 *
 * Cycles the overlay display mode (0 = none, 1 = type1, 2 = type2) based
 * on the two capability flags of the nav context (+0x84 = has type1,
 * +0x12c = has type2). Updates every widget in the selector's container:
 * type-0xb widgets (0x44) show in mode 1, others in mode 2 (flag bit0 of
 * +0x4c); visible ones with bit0 of +0x29 are shown (vtable 0x18) and
 * queued into the draw list (mgr+0x38). Mirrors the mode into the UI
 * manager status byte +0x1a15 (bit3 = type1 active, bit4 = type2).
 */
#include "types.h"
#include "QuadzillaMenuItem_OverlaySelector.h"

extern void  MenuBase_ctor(void *this);                     /* FUN_002c5880 */
extern void  MenuPage_cleanup(void *this, u32 flag);        /* FUN_002c5980 */
extern void  Fun_delete(void *ptr);                         /* FUN_00103e70 */
extern void *g_game;                                        /* 0x00404818 */
extern void *Selector_get(void *list, s32 idx);             /* FUN_002c96b0 */
extern void  Selector_enqueue(void *drawlist, void *w);     /* FUN_002c9710 */
extern void  MenuPage_dispatch(void *page, s32 code, u64 arg); /* FUN_002c5a40 */

QuadzillaMenuItem_OverlaySelector *QuadzillaMenuItem_OverlaySelector_ctor(
    QuadzillaMenuItem_OverlaySelector *this)
{
    MenuBase_ctor(this);
    this->vtable = (void *)0x0045dab0;   /* +0x2c */
    this->pageId = 0;                    /* +0x48 */
    return this;
}

QuadzillaMenuItem_OverlaySelector *QuadzillaMenuItem_OverlaySelector_dtor(
    QuadzillaMenuItem_OverlaySelector *this, short flag)
{
    if (this != NULL) {
        this->vtable = (void *)0x0045dab0;
        MenuPage_cleanup(this, 0);
        if (0 < flag)
            Fun_delete(this);
    }
    return this;
}

static s32 next_mode(s32 mode, s32 dir, s32 hasType1, s32 hasType2)
{
    if (dir == 1) {                      /* next */
        if (mode == 2) return 0;
        if (mode == 1) return hasType2 ? 2 : 0;
        /* mode == 0 */
        if (hasType1) return 1;
        return hasType2 ? 2 : 0;
    }
    /* dir == 0: previous */
    if (mode == 2) return hasType1 ? 1 : 0;
    if (mode == 1) return 0;
    if (hasType2) return 2;
    return hasType1 ? 1 : 0;
}

u32 QuadzillaMenuItem_OverlaySelector_action(
    QuadzillaMenuItem_OverlaySelector *this, s32 code, u64 arg)
{
    if (code != 0 && code != 1)
        return 0;

    u32 mgr29c = *(u32 *)((char *)g_game + 0x29c);
    u32 ctx = *(u32 *)(mgr29c + 0xc0);
    s32 hasType1 = *(s32 *)(ctx + 0x84) != 0;
    s32 hasType2 = *(s32 *)(ctx + 300) != 0;
    s32 mode = *(s32 *)(ctx + 0x128);
    s32 dir = code;   /* 1 = next, 0 = previous */
    mode = next_mode(mode, dir, hasType1, hasType2);
    *(s32 *)(ctx + 0x128) = mode;

    /* update selector widgets */
    u32 container = this->pageId;        /* +0x48 */
    s32 count = *(s32 *)(container + 0x14);
    BOOL any = FALSE;
    for (s32 i = 0; i < count; i++) {
        void *w = Selector_get(container + 0x14, i);
        if (w == 0)
            continue;
        any = TRUE;
        BOOL visible;
        if (*(s32 *)((char *)w + 0x44) == 0xb)
            visible = (mode == 1);
        else
            visible = (mode == 2);
        if (visible)
            *(u8 *)((char *)w + 0x4c) |= 1;
        else
            *(u8 *)((char *)w + 0x4c) &= (u8)~1;
        if ((*(u8 *)((char *)w + 0x4c) & 1) != 0 && (*(u8 *)((char *)w + 0x29) & 1) != 0) {
            ((void (**)(void *))(*(void **)(*(u32 *)((char *)w + 8) + 0x18)))(w);
            Selector_enqueue((void *)(ctx + 0x38), w);
        }
    }

    if (any) {
        u32 listOwner = *(u32 *)(ctx + 0xd8);
        s32 n = *(s32 *)(listOwner + 0xa4);
        u32 *items = *(u32 **)(listOwner + 0xa0);
        s32 k = 0;
        for (s32 i = 0; i < n; i++) {
            if (*(s16 *)(*(u32 *)((char *)items + k) + 0x38) == 1) {
                *(u32 *)(items[i] + 0x48) = 1;
                break;
            }
            k += 4;
        }
    }

    /* mirror mode into the UI manager status byte */
    u32 mgr298 = *(u32 *)((char *)g_game + 0x298);
    u8 *st = (u8 *)(mgr298 + 0x1a15);
    if (mode == 0) {
        *st &= (u8)~0x08;
        *st &= (u8)~0x10;
    } else if (mode == 2) {
        *st &= (u8)~0x08;
        *st |= 0x10;
    } else {
        *st |= 0x08;
        *st &= (u8)~0x10;
    }
    MenuPage_dispatch(this, code, arg);
    return 1;
}

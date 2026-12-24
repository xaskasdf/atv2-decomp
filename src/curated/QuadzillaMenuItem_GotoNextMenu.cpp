/* QuadzillaMenuItem_GotoNextMenu.cpp — curated reconstruction
 * Addresses: ctor 0x002c81a0, dtor 0x002c81e0, action 0x002c8240 (572B)
 * Semantics verified against byte-exact wrappers (oracle).
 *
 * "Go to next menu" item. On code 4: scans available peers
 * (FUN_00339330 over the net lib), navigates to the bound page (vtable 0x78)
 * and sets the page-stack mode — 3 on the normal path, 0xb when a page
 * transition is already pending (pages->0x13c). Depending on a Game-string
 * comparison (0x4386e0) the page is prepared via FUN_002c4060/002c4730
 * (or FUN_002c3f10 in the pending path); otherwise FUN_002c44a0 clears it.
 */
#include "types.h"
#include "QuadzillaMenuItem_GotoNextMenu.h"

extern void  MenuBase_ctor(void *this);                     /* FUN_002c5880 */
extern void  MenuPage_cleanup(void *this, u32 flag);        /* FUN_002c5980 */
extern void  Fun_delete(void *ptr);                         /* FUN_00103e70 */
extern void *g_game;                                        /* 0x00404818 */
extern void  Net_scanForMenu(u32 handleA, u8 id, s32 *out); /* FUN_00339330 */
extern void  MenuPage_dispatch(void *page, s32 code, u64 arg); /* FUN_002c5a40 */
extern void  Pages_prepare(u32 pages, u32 pageId);          /* FUN_002c4060 */
extern void  Pages_prepareAlt(u32 pages, u32 pageId);       /* FUN_002c4730 */
extern void  Pages_preparePending(u32 pages, u32 pageId);   /* FUN_002c3f10 */
extern void  Pages_clear(u32 pages);                        /* FUN_002c44a0 */
extern void *Str_findGameRef(void *obj, const char *name);  /* FUN_0036f6b0 */
extern void *Fn_vtableCall20(void);                         /* vtable +0x20 */

QuadzillaMenuItem_GotoNextMenu *QuadzillaMenuItem_GotoNextMenu_ctor(
    QuadzillaMenuItem_GotoNextMenu *this)
{
    MenuBase_ctor(this);
    this->vtable = (void *)0x0045da10;
    this->pageId = 0;
    return this;
}

QuadzillaMenuItem_GotoNextMenu *QuadzillaMenuItem_GotoNextMenu_dtor(
    QuadzillaMenuItem_GotoNextMenu *this, short flag)
{
    if (this != NULL) {
        this->vtable = (void *)0x0045da10;
        MenuPage_cleanup(this, 0);
        if (0 < flag)
            Fun_delete(this);
    }
    return this;
}

u32 QuadzillaMenuItem_GotoNextMenu_action(
    QuadzillaMenuItem_GotoNextMenu *this, s32 code, u64 arg)
{
    if (code != 4)
        return 0;

    u32 mgr298 = *(u32 *)((char *)g_game + 0x298);
    u32 mgr29c = *(u32 *)((char *)g_game + 0x29c);
    u32 nav = *(u32 *)(mgr29c + 0xc0);
    u32 pages = *(u32 *)(nav + 0xf4);
    s32 scanResult;
    Net_scanForMenu(*(u32 *)(mgr298 + 0x540),
                    *(u8 *)(*(u32 *)(mgr298 + 0x544) + 0x6c3), &scanResult);
    ((void (**)(u32, u32, u32))(*(u32 *)(*(u32 *)(pages + 8) + 0x78)))(
        pages, this->pageId, *(u32 *)((char *)this + 0x88));

    if (*(s32 *)(pages + 0x13c) == 0) {
        *(u32 *)(pages + 0x160) = 3;
        if (scanResult == 1) {
            void *obj = ((void *(*)(void *))(*(void **)(*(u32 *)(*(u32 *)this + 8) + 0x20)))();
            if (Str_findGameRef(obj, (const char *)0x4386e0) == 0)
                Pages_prepare(pages, this->field_48);
            else
                Pages_prepareAlt(pages, this->field_48);
        } else {
            Pages_clear(pages);
        }
    } else {
        *(u32 *)(pages + 0x160) = 0xb;
        if (scanResult == 1)
            Pages_preparePending(pages, this->field_48);
        else
            Pages_clear(pages);
    }
    ((void (**)(u32))(*(u32 *)(*(u32 *)(this->pageId ? this->pageId : (u32)this->pageId, 0) + 8) + 0x7c))();
    MenuPage_dispatch(this, 4, arg);
    return 1;
}

/* EnableOnSelect.cpp — curated reconstruction
 * Addresses: helper 0x00234730, ctor 0x00234770, dtor 0x002347b0,
 *            input-handler 0x00234a30 (376B), key-mapper 0x00234bb0 (792B)
 * Semantics verified against byte-exact wrappers (oracle).
 *
 * UI input dispatch: 4 event buckets; the handler hit-tests (vtable 0x74 of
 * the quadtree context singleton 0x489038), enables/disables each widget
 * node by its widget->0x38 state, dispatches vtable 0x94 on the enabled
 * ones and notifies the page (0x14c vtable 0x78). The key mapper maps the
 * virtual key range 0x23..0x32 (in order) to page codes.
 */
#include "types.h"
#include "EnableOnSelect.h"

extern void  Base_ctor(void *this);                      /* FUN_00105b30 */
extern void  Base_cleanup(void *this, u32 flag);         /* FUN_00105c10 */
extern void  Fun_delete(void *ptr);                      /* FUN_00103e70 */
extern void  Fun_free_hdr(void *ptr);                    /* FUN_00103f20 */
extern void *g_quadCtx2;                                 /* 0x00489038 */
extern long  EnableOnSelect_hitTest(void *this, u64 p2, u64 p3, s32 *bucket, u32 *coord); /* vt 0x74 */
extern long  Key_check(u32 vk, u32 type, u64 keys, s64 flag); /* FUN_00121cb0 */
extern void  EnableOnSelect_tail(void *this, s32 code, u64 arg); /* FUN_00106920 */

/* helper: stamp a value across all records in the bucket list */
void EnableOnSelect_setAll(s32 *list, s32 value)
{
    s32 off = 0;
    for (s32 i = 0; i < list[1]; i++) {
        *(s32 *)(*list + off) = value;
        off += 4;
    }
    list[5] = value;
    list[4] = 1;
}

/* ctor */
EnableOnSelect *EnableOnSelect_ctor(EnableOnSelect *this)
{
    Base_ctor(this);
    *(void **)((char *)this + 8) = (void *)0x004584b0;   /* vtable */
    this->buckets = 0;   /* +0x38: 4 bucket lists */
    return this;
}

/* dtor: free every node in all 4 buckets, then the bucket array */
EnableOnSelect *EnableOnSelect_dtor(EnableOnSelect *this, short flag)
{
    if (this != NULL) {
        this->vtable = (void *)0x004584b0;
        for (s32 i = 0; i < 4; i++) {
            u32 *bucket = *(u32 **)(this->buckets + i * 4);
            u32 *node = (u32 *)*bucket;
            while (node != 0) {
                u32 next = node[2];
                Fun_delete((void *)node);
                node = (u32 *)next;
            }
            Fun_delete(bucket);
        }
        Fun_free_hdr((void *)this->buckets);
        this->buckets = 0;
        Base_cleanup(this, 0);
        if (0 < flag)
            Fun_delete(this);
    }
    return this;
}

/* input handler: hit-test -> enable/disable -> dispatch */
void EnableOnSelect_onInput(EnableOnSelect *this, u64 param_2, u64 param_3)
{
    ((void (**)(void *, u32))(*(void **)(*(u32 *)g_quadCtx2 + 0x50) + 0x24))(g_quadCtx2, 1);
    ((void (**)(void *))(*(void **)(*(u32 *)g_quadCtx2 + 0x50) + 0x28))(g_quadCtx2);

    s32 bucketIdx = 0;
    u32 coord = 0;
    long hit = EnableOnSelect_hitTest(this, param_2, param_3, &bucketIdx, &coord);
    if (hit != 0 && *(s32 *)(*(u32 *)((char *)this + 0x30) + 0x14c) != 0) {
        if (*(s32 *)(*(u32 *)((char *)this + 0x30) + 0x14c) == 0)
            return;
        u32 *bucket = *(u32 **)(this->buckets + bucketIdx * 4);
        /* pass 1: enable flag per node (widget +0x38 == 0 -> enabled) */
        for (u32 *node = (u32 *)*bucket; node != 0; node = (u32 *)node[2])
            node[1] = (*(s32 *)(*(u32 *)node[0] + 0x38) == 0) ? 0 : 1;
        /* pass 2: dispatch enabled widgets (vtable 0x94) */
        for (u32 *node = (u32 *)*bucket; node != 0; node = (u32 *)node[2]) {
            if (node[1] != 0)
                ((void (**)(u32, u64, u64, s32, u32))(*(u32 *)(*(u32 *)node[0] + 8) + 0x94))(
                    node[0], param_2, param_3, bucketIdx, coord);
        }
        /* notify page */
        u32 pages = *(u32 *)((char *)this + 0x30) + 0x14c;
        ((void (**)(u32, s32, u32))(*(u32 *)(*(u32 *)pages + 8) + 0x78))(pages, bucketIdx, coord);
    }
    EnableOnSelect_tail(this, param_2, param_3);
}

/* key mapper: virtual keys 0x23..0x32 map to the same page codes, in order */
u32 EnableOnSelect_mapKey(u64 keys, u64 param_2, u64 param_3, u32 *outCode, u32 *outCoord)
{
    *outCode = 0;
    *outCoord = 0;
    for (u32 vk = 0x23; vk <= 0x32; vk++) {
        if (Key_check(vk, 2, param_2, (s64)0xffffffff80000000LL) != 0) {
            *outCode = *(u32 *)(param_2 + 8);
            *outCoord = vk;
            return 1;
        }
    }
    return 0;
}

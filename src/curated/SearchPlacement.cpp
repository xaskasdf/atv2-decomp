/* SearchPlacement.cpp - curated reconstruction of TU "SearchPlacement.cpp"
 * (0x1a4eb0-0x1a593f, asserts at 0x4220e0): SearchPlacement (0x30 B, no
 * vtable; see curated/search_node.h), where a searchable object is held
 * in the portal zones. PSXMemoryCard.cpp ends before it; the portal TU
 * follows at 0x1a5940.
 *
 * An object is held by its node's search method under a key for its box.
 * Where it reaches into a portal, it is held by the node behind it too
 * (an extra placement). As it moves it follows the portals it crosses
 * into other nodes; the extras come and go with the portals it overlaps.
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/vcall.h"
#include "curated/search_node.h"

extern float sqrtf(float x);                                                    /* sqrt.s */
extern NodePool *NodePool_ctor(NodePool *self, s32 nodeSize, s32 count);       /* FUN_00107ff0 */
extern void *NodePool_Alloc(NodePool *self);                                    /* FUN_001080e0 */
extern void  NodePool_Free(NodePool *self, void *node);                         /* FUN_001081f0 */

static const char kFile[] = "SearchPlacement.cpp";

/* the extras' pool, shared by every placement while one exists */
static NodePool *s_pool = NULL;                 /* 0x004985c8 */
static s32 s_count = 0;                         /* 0x004985d0 placements alive */

/* the placement node searches start from when given none (set by the
   game) */
SearchPlacement *g_defaultPlacement = NULL;     /* 0x004985d8 */

#define SM_KEY_POINT(m, c) \
    VIRTUAL_CALL((m), vptr, SM_SLOT_KEY_POINT, u32 (*)(SearchMethod *, const Vec4 *, s32))((m), (c), 0)
#define SM_KEY_BOX(m, c, h, k) \
    VIRTUAL_CALL((m), vptr, SM_SLOT_KEY_BOX, u32 (*)(SearchMethod *, const Vec4 *, const Vec4 *, u32))( \
        (m), (c), (h), (k))
#define SM_INSERT(m, o, k, c, h) \
    VIRTUAL_CALL((m), vptr, SM_SLOT_INSERT, void (*)(SearchMethod *, void *, u32, const Vec4 *, const Vec4 *))( \
        (m), (o), (k), (c), (h))
#define SM_UPDATE(m, o, k, c, h) \
    VIRTUAL_CALL((m), vptr, SM_SLOT_UPDATE, void (*)(SearchMethod *, void *, u32, const Vec4 *, const Vec4 *))( \
        (m), (o), (k), (c), (h))
#define SM_REMOVE(m, o, k) \
    VIRTUAL_CALL((m), vptr, SM_SLOT_REMOVE, void (*)(SearchMethod *, void *, u32))((m), (o), (k))

static void SearchPlacement_Place(SearchPlacement *self, struct SearchableObject *obj,
                                  const Vec4 *center, const Vec4 *half, float radius);
static void SearchPlacement_UpdateExtras(SearchPlacement *self, struct SearchableObject *obj,
                                         const Vec4 *center, const Vec4 *half, float radius);
static void SearchPlacement_UpdateLocal(SearchPlacement *self, struct SearchableObject *obj,
                                        const Vec4 *center, const Vec4 *half);

/* 0x001a4eb0 (152 B) the first one makes the pool (0x1000 extras) */
SearchPlacement *SearchPlacement_ctor(SearchPlacement *self)
{
    void *mem;

    VU0_SET_DEFAULT(&self->pos);   /* (vf0) */
    if (s_pool == NULL) {
        mem = Mem_New(0x38, kFile, 18);
        if (mem != NULL)
            mem = (__typeof__(mem))NodePool_ctor((NodePool *)mem, sizeof(SearchExtra), 0x1000);
        s_pool = (__typeof__(s_pool))mem;
    }
    self->extra = NULL;
    self->node = NULL;
    self->method = NULL;
    self->field_c = NULL;
    self->field_10 = 0.0f;
    self->key = 0;
    s_count++;
    return self;
}

/* 0x001a4f50 (152 B) the last one releases the pool */
SearchPlacement *SearchPlacement_dtor(SearchPlacement *self, short flag)
{
    if (self != NULL) {
        s_count--;
        if (s_count == 0 && s_pool != NULL) {
            VIRTUAL_CALL(s_pool, vptr, 0x10, s32 (*)(NodePool *))(s_pool);                  /* Release */
            s_pool = NULL;
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a4ff0 (236 B) obj into the space (a SearchNode) by its method mode
   (1 or 2), under the key of the box center/half; then the extras */
void Search_Insert(SearchPlacement *self, struct SearchableObject *obj, void *space, s32 mode,
                   const Vec4 *center, const Vec4 *half, float radius)
{
    SearchMethod *m;
    u32 key;

    m = SearchNode_GetMethod(((SearchNode *)space), mode);
    key = SM_KEY_BOX(m, center, half, 0);
    SM_INSERT(m, obj, key, center, half);
    self->node = ((SearchNode *)space);
    self->method = m;
    self->key = key;
    self->extra = NULL;
    self->pos = *center;
    SearchPlacement_Place(self, obj, center, half, radius);
}

/* 0x001a50e0 (328 B) extras in the nodes behind the portals of its node
   that the sphere (center, radius) reaches into */
static void SearchPlacement_Place(SearchPlacement *self, struct SearchableObject *obj,
                                  const Vec4 *center, const Vec4 *half, float radius)
{
    SearchExtra *e;
    SearchNode *target;
    SearchPortal *p;
    SearchMethod *m = self->method;
    float dist;
    u32 key;

    for (p = self->node->portals; p != NULL; p = p->next) {
        if (!Portal_Overlap(p->portal, center, radius, &dist))
            continue;
        p->nearDist = p->farDist = dist;
        target = p->target;
        m = SearchNode_GetMethod(target, m->field_10);
        key = SM_KEY_BOX(m, center, half, 0);
        if (key == 0)
            continue;
        SM_INSERT(m, obj, key, center, half);
        e = (SearchExtra *)NodePool_Alloc(s_pool);
        e->key = key;
        e->node = target;
        e->method = m;
        e->portal = p->portal;
        e->dist = dist;
        e->next = self->extra;
        self->extra = e;
    }
}

static inline void Search_Update_In(SearchPlacement *self, struct SearchableObject *obj, const Vec4 *center, const Vec4 *half, float radius)
{
    SearchPortal *p;
    SearchNode *node = self->node, *prev;
    SearchExtra *next, *e;
    SearchMethod *m;

    if (node == NULL)
        return;
    p = node->portals;
    if (p == NULL) {
        SearchPlacement_UpdateLocal(self, obj, center, half);
    } else {
    prev = NULL;
    while (p != NULL) {
        if (p->target != prev && Portal_Crossed(p->portal, &self->pos, center, NULL)) {
            prev = node;
            node = p->target;
            p = node->portals;
        } else {
            p = p->next;
        }
    }

    if (node != self->node) {
        /* out of every node, then into the new one */
        m = self->method;
        SM_REMOVE(m, obj, self->key);
        for (e = self->extra; e != NULL; e = next) {
            SM_REMOVE(e->method, obj, e->key);
            next = e->next;
            NodePool_Free(s_pool, e);
        }
        self->extra = NULL;
        self->node = node;
        m = self->method = SearchNode_GetMethod(node, m->field_10);
        self->key = SM_KEY_POINT(m, center);
        SM_INSERT(m, obj, self->key, center, half);
        SearchPlacement_Place(self, obj, center, half, radius);
    } else {
        SearchMethod *m;
        u32 key;

        m = self->method;
        key = SM_KEY_BOX(m, center, half, self->key);
        if (key != self->key) {
            SM_REMOVE(m, obj, self->key);
            SM_INSERT(m, obj, key, center, half);
            self->key = key;
        } else {
            SM_UPDATE(m, obj, key, center, half);
        }
        SearchPlacement_UpdateExtras(self, obj, center, half, radius);
    }
    }
    self->pos = *center;
}

/* 0x001a5230 (628 B): obj moved to center: it follows the portals it
   crossed since pos (not straight back); in a new node it is placed
   afresh, else its key and extras are brought up to date */
void Search_Update(SearchPlacement *self, struct SearchableObject *obj, const Vec4 *center, const Vec4 *half, float radius)
{
    Search_Update_In(self, obj, center, half, radius);
}

/* the method's calls made on the object itself, without VIRTUAL_CALL's
   forwarder (its temporaries change UpdateExtras' register numbering) */
#define SM_KEY_BOX_ON(m, c, h, k) \
    (((VCall3<OFFSET_OF(SearchMethod, vptr), (SM_SLOT_KEY_BOX - 8) / 4, u32, const Vec4 *, const Vec4 *, u32> *)(m))->call((c), (h), (k)))
#define SM_INSERT_ON(m, o, k, c, h) \
    (((VCall4<OFFSET_OF(SearchMethod, vptr), (SM_SLOT_INSERT - 8) / 4, void, void *, u32, const Vec4 *, const Vec4 *> *)(m))->call((o), (k), (c), (h)))
#define SM_UPDATE_ON(m, o, k, c, h) \
    (((VCall4<OFFSET_OF(SearchMethod, vptr), (SM_SLOT_UPDATE - 8) / 4, void, void *, u32, const Vec4 *, const Vec4 *> *)(m))->call((o), (k), (c), (h)))
#define SM_REMOVE_ON(m, o, k) \
    (((VCall2<OFFSET_OF(SearchMethod, vptr), (SM_SLOT_REMOVE - 8) / 4, void, void *, u32> *)(m))->call((o), (k)))

static inline void SearchPlacement_UpdateExtras_In(SearchPlacement *self, struct SearchableObject *obj,
                                         const Vec4 *center, const Vec4 *half, float radius)
{
    SearchNode *target;
    SearchExtra *n;
    SearchExtra *found;
    SearchExtra *e;
    u32 key;
    SearchMethod *m;
    SearchPortal *p;
    float moved;
    float dist;

    {
        Vec4 t_;
        Vec4 d;
        VEC4_SET(&t_, center->x - self->pos.x, center->y - self->pos.y, center->z - self->pos.z, 1.0f);
        d = t_;
        moved = SQRTF(d.x * d.x + d.y * d.y + d.z * d.z);
    }
    m = self->method;
    target = self->node;
    for (p = target->portals; p != NULL; p = p->next) {
        p->nearDist = p->nearDist - moved;
        p->farDist = p->farDist + moved;
        for (found = self->extra; found != NULL; found = found->next)
            if (found->node == p->target)
                break;
        if (Portal_Overlap(p->portal, center, radius, &dist)) {
            e = self->extra;                /* (the first extra, not the one found: as the
                                               original) */
            if (e != NULL) {
                m = e->method;
                key = SM_KEY_BOX_ON(m, center, half, e->key);
                if (key != e->key) {
                    SM_REMOVE_ON(m, obj, e->key);
                    SM_INSERT_ON(m, obj, key, center, half);
                    e->key = key;
                } else {
                    SM_UPDATE_ON(m, obj, key, center, half);
                }
            } else {
                p->nearDist = p->farDist = dist;
                target = p->target;
                m = SearchNode_GetMethod(target, m->field_10);
                key = SM_KEY_BOX_ON(m, center, half, 0);
                if (key != 0) {
                    SM_INSERT_ON(m, obj, key, center, half);
                    n = (SearchExtra *)NodePool_Alloc(s_pool);
                    n->key = key;
                    n->node = target;
                    n->method = m;
                    n->portal = p->portal;
                    n->dist = dist;
                    n->next = self->extra;
                    self->extra = n;
                }
            }
        } else if (found != NULL) {
            p->nearDist = 0.0f;
            p->farDist = 3.4028235e38f;
            SM_REMOVE_ON(found->method, obj, found->key);
            self->extra = found->next;      /* (unlinked from the head: as the original) */
            NodePool_Free(s_pool, found);
        }
    }
}

/* 0x001a54b0 (748 B): the portals' overlap bounds widen by the distance
   moved; a portal still overlapped keeps (or gets) its extra, one left
   loses it */
static void SearchPlacement_UpdateExtras(SearchPlacement *self, struct SearchableObject *obj,
                                         const Vec4 *center, const Vec4 *half, float radius)
{
    SearchPlacement_UpdateExtras_In(self, obj, center, half, radius);
}

/* 0x001a57a0 (264 B) in a node without portals: the key follows the box
   (0: out of the method) */
static void SearchPlacement_UpdateLocal(SearchPlacement *self, struct SearchableObject *obj,
                                        const Vec4 *center, const Vec4 *half)
{
    SearchMethod *m = self->method;
    u32 key = SM_KEY_BOX(m, center, half, self->key);

    if (key != self->key) {
        if (key == 0) {
            SM_REMOVE(m, obj, self->key);
        } else {
            SM_REMOVE(m, obj, self->key);
            SM_INSERT(m, obj, key, center, half);
        }
    } else {
        SM_UPDATE(self->method, obj, key, center, half);
    }
    self->key = key;
}

/* 0x001a58b0 (136 B) obj out of its node and the extras (the list is
   left as it was) */
void Search_Remove(SearchPlacement *self, struct SearchableObject *obj)
{
    SearchExtra *e, *next;

    SM_REMOVE(self->method, obj, self->key);
    for (e = self->extra; e != NULL; e = next) {
        SM_REMOVE(e->method, obj, e->key);
        next = e->next;
        NodePool_Free(s_pool, e);
    }
}

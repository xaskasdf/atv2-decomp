/* Quadtree.cpp - curated reconstruction of TU "Quadtree.cpp"
 * (0x161800-0x1640cf, asserts at 0x41fbb8): QuadTree (vtable 0x452d70 :
 * SearchMethod), the scene's spatial index over x/z, and QuadTreeNode
 * (vtable 0x452d50). PSXVideoCard.cpp ends before it; RenderTarget.cpp
 * follows at 0x1640d0.
 *
 * Building the tree, keys, insert/update/remove and the node item lists
 * (0x161800-0x162b7f); area searches read one object at a time
 * (BeginArea/NextObject over a list of result records) and box queries
 * into a buffer (0x162b80-0x1637ff); the node walks that build a list or
 * collect from the viewer's side, back to front (0x163810-0x163fbf); then
 * AllocChildren, AddItems and SearchMethod's two empty slots.
 *
 * It replaces the earlier partial Quadtree.cpp/QuadtreeNode.cpp/QuadTree.cpp
 * files. The readable modules RenderTarget.c.gen, Quadtree.c and others
 * hold this TU; slots 4-6 (0x161c00-0x16205f), slot 8 (0x162410) and the
 * node functions 0x162800-0x162a2f are missing from the catalog. Checked
 * against the disassembly.
 */
#include "curated/game_object.h"
#include "curated/quadtree.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

extern void *Mem_New(u32 size, const char *file, int line);                    /* FUN_00103e30 */
extern void  Mem_Delete(void *ptr);                                             /* FUN_00103e70 */
extern void *Mem_AllocTemp(u32 size, const char *file, int line);               /* FUN_00103c20 */
extern void *Mem_Realloc(void *ptr, u32 size, const char *file, int line);     /* FUN_00103cf0 */
extern void  Mem_Free(void *ptr, const char *file, int line);                   /* FUN_00103df0 */
extern "C" void *memset(void *dst, int c, u32 n);                                   /* FUN_0036cb20 */

/* fixed-size element pools (BaseObjects; released through slot 2) */
extern NodePool *NodePool_ctor(NodePool *self, s32 nodeSize, s32 count);       /* FUN_00107ff0 */
extern void *NodePool_Alloc(NodePool *self);                                    /* FUN_001080e0 */
extern void  NodePool_Free(NodePool *self, void *node);                         /* FUN_001081f0 */
extern void  NodePool_Reset(NodePool *self);                                    /* FUN_00108370 */

static const char kFile[] = "Quadtree.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
QuadTree * g_quadtreeCtx;                           /* 0x00489020 */
float g_quadtreeCellSize;                           /* 0x00489028 */

#define QT_CALL(t, slot, T)     VIRTUAL_CALL((t), vptr, (slot), T)
#define CHILD_INDEX(x, z, mask) (((((x) & (mask)) != 0) << 1) + (((z) & (mask)) != 0))

QuadTreeNode *QuadTreeNode_ctor(QuadTreeNode *self);
QuadTreeNode *QuadTreeNode_AllocChildren(QuadTreeNode *self);
void QuadTreeNode_AddItem(QuadTreeNode *self, void *obj);
int  QuadTreeNode_RemoveItem(QuadTreeNode *self, void *obj);
QuadResult *QuadTreeNode_GatherInRect(QuadTreeNode *self, QuadResult *list, s32 lx, s32 lz,
                                      s32 hx, s32 hz, s32 x0, s32 z0, s32 size, s32 minSize);
QuadResult *QuadTreeNode_GatherAll(QuadTreeNode *self, QuadResult *list);
void QuadTreeNode_CollectInRect(QuadTreeNode *self, s32 lx, s32 lz, s32 hx, s32 hz, s32 x0,
                                s32 z0, s32 size, s32 minSize);
void QuadTreeNode_CollectAll(QuadTreeNode *self);
void QuadTree_CollectItems(QuadTree *self, QuadItems *items);
void QuadTree_AddItems(QuadTree *self, QuadItems *items, s32 tag);
void QuadTree_Init(QuadTree *self, float minX, float minZ, float maxX, float maxZ, float minCell);

/* widens a node's height range to take lo .. hi (inlined repeatedly) */
#define GrowHeight(node, lo, hi) \
    do { \
    float a = (node)->centerY - (node)->halfY; \
    float b = (node)->centerY + (node)->halfY; \
 \
    if ((lo) < a) \
        a = (lo); \
    if (!((hi) <= b)) \
        b = (hi); \
    (node)->centerY = (a + b) / 2.0f; \
    (node)->halfY = (b - a) / 2.0f; \
    } while (0)

/* 0x00161800 (76 B) empties the bookkeeping; the tree becomes the
   current one */
void QuadTree_Reset(QuadTree *self)
{
    g_quadtreeCtx = self;
    self->nodeCount = 0;
    self->field_88c = -1;
    SBIT_OF(self->flagsA0, 0, 0) = 0;
    self->objectCount = 0;
    self->ownCapacity = 0;
    self->results = NULL;
    self->resultCount = 0;
    self->ownBuffer = NULL;
    self->resultCapacity = 0;
    self->minCell = 0.0f;
}

/* 0x00161850 (148 B) QuadTree::QuadTree over the box (the y range is not
   used); minCell is the smallest cell size in world units */
QuadTree *QuadTree_ctor(QuadTree *volatile self, float minX, float minY, float minZ, float maxX, float maxY,
                        float maxZ, float minCell)
{
    SearchMethod_ctor((SearchMethod *)self);
    self->vptr = QuadTree_vtable;
    QuadTree_Reset(self);
    QuadTree_Init(self, minX, minZ, maxX, maxZ, minCell);
    return self;
}

/* a node pool newed for line (a new-expression: no named temporary) */
static inline void *QT_NewPool(s32 size, s32 count, int line)
{
    void *p = Mem_New(0x38, kFile, line);

    if (p != NULL)
        p = NodePool_ctor((NodePool *)p, size, count);
    return p;
}

/* 0x001618f0 (464 B) the root, the scale (0x8000 cells over the longer
   side), the cell size of each level down to minCell (at most 12
   levels), and the item and result pools */
void QuadTree_Init(QuadTree *self, float minX, float minZ, float maxX, float maxZ, float minCell)
{
    s32 minCells, n;
    float longer;
    void *mem;

    self->root = QT_CALL(self, QT_SLOT_CREATE_NODE, QuadTreeNode *(*)(QuadTree *))(self);
    self->minX = minX;
    self->maxX = maxX;
    self->minZ = minZ;
    self->maxZ = maxZ;
    self->sizeX = maxX - minX;
    self->sizeZ = maxZ - minZ;
    self->minCell = minCell;
    longer = FMAX(self->sizeX, self->sizeZ);  /* max.s */
    self->scale = 32768.0f / longer;
    g_quadtreeCellSize = 1.0f / self->scale;
    minCells = (s32)(minCell * self->scale);
    self->depth = 0;
    n = 0x8000;
    do {
        n >>= 1;
        self->levelSize[self->depth++] = n;
    } while (self->depth < 12 && n > minCells);
    self->depth--;
    self->minCellCells = self->levelSize[self->depth];
    BIT_OF(self->flags, 0, 0) = 0;
    self->searchStamp = 0;
    self->areaCursor = NULL;
    self->areaHead = NULL;
    self->areaIndex = 0;
    self->field_b4 = 0;
    self->resultPool = (__typeof__(self->resultPool))QT_NewPool(sizeof(QuadResult), 0x1000, 133);
    mem = Mem_New(0x38, kFile, 134);
    if (mem != NULL)
        mem = (__typeof__(mem))NodePool_ctor((NodePool *)mem, sizeof(QuadItems), 0x1000);
    self->itemPool = (__typeof__(self->itemPool))mem;
}

/* 0x00161ac0 (56 B) vtable slot 17 */
QuadTreeNode *QuadTree_CreateNode(QuadTree *self)
{
    void *mem = Mem_New(sizeof(QuadTreeNode), kFile, 142);

    {
        QuadTreeNode *g_ = (QuadTreeNode *)mem;

        if (mem != NULL)
            g_ = QuadTreeNode_ctor((QuadTreeNode *)mem);
        return g_;
    }
}

/* 0x00161b00 (248 B) QuadTree::~QuadTree (vtable slot 0): the nodes keep
   their item lists (the pools go as a whole) */
QuadTree *QuadTree_dtor(QuadTree *self, short flag)
{
    if (self != NULL) {
        self->vptr = QuadTree_vtable;
        g_quadtreeCtx = self;
        SBIT_OF(self->flagsA0, 0, 0) = 1;
        if (self->ownBuffer != NULL)
            Mem_Free(self->ownBuffer, kFile, 156);
        if (self->root != NULL)                             /* delete root (virtual) */
            if (self->root != NULL)
                VIRTUAL_CALL(self->root, vptr, QTN_SLOT_DTOR, void (*)(QuadTreeNode *, short))(self->root, 1);
        if (self->itemPool != NULL)
            VIRTUAL_CALL_AT(8, 0x10, void (*)(void *))(self->itemPool);
        if (self->resultPool != NULL)
            VIRTUAL_CALL_AT(8, 0x10, void (*)(void *))(self->resultPool);
        SearchMethod_dtor((SearchMethod *)self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00161c00 (32 B, missing from the catalog) vtable slot 4: the key of a
   point */
u32 QuadTree_KeyForPoint(QuadTree *self, const Vec4 *p)
{
    return QT_CALL(self, 0x1c, u32 (*)(QuadTree *, s32, float, float, float))(self, 0, p->x, p->y,
                                                                            p->z);
}

/* 0x00161c20 (304 B, missing from the catalog) vtable slot 5: the key of a
   point at the deepest level: the quadrant bit of the cell it falls in and
   that cell pair's corner. 0 outside. z is checked against sizeX (as in
   the original). */
u32 QuadTree_KeyForXYZ(QuadTree *self, s32 unused, float x, float y, float z)
{
    s32 xq, zq, q;
    s32 cx, cz, lowMask, highMask, xl, zl, k;

    x = x - self->minX;
    z = z - self->minZ;
    if (x < 0.0f || !(x <= self->sizeX) || z < 0.0f || !(z <= self->sizeX))
        return 0;
    x = x * self->scale;
    z = z * self->scale;
    FTOI_STORE_S(cx, x);
    FTOI_STORE_S(cz, z);
    k = self->minCellCells - 1;
    lowMask = ~k;
    k += self->minCellCells;
    highMask = ~k;
    xq = cx & lowMask;
    xl = cx & highMask;
    zq = cz & lowMask;
    zl = cz & highMask;
    xq = xl != xq;
    q = xq << 1;
    zq = zl != zq;
    q = 0x10 << (q | zq);
    if (!(xl < 0x8000))
        xl = 0x7fff;
    if (!(zl < 0x8000))
        zl = 0x7fff;
    return self->depth | (q | ((xl << 17) | (zl << 5)));
}

/* 0x00161d50 (784 B, missing from the catalog) vtable slot 6: the key of a
   box (center, half extents), clipped to the tree: the deepest level whose
   cell holds it, one level up when its corners still fall more than a cell
   apart, the quadrants it spans from its aligned corner, and that corner.
   0 outside. */
u32 QuadTree_KeyForBox(QuadTree *self, const Vec4 *center, const Vec4 *half)
{
    float lx = center->x - half->x, lz = center->z - half->z;
    float hx = center->x + half->x, hz = center->z + half->z;
    s32   x0, z0, x1, z1;
    s32   level, size, mask, dx, dz;
    u32   quads;

    if (lx < self->minX)
        lx = self->minX;
    if (!(hx <= self->maxX))
        hx = self->maxX;
    if (lz < self->minZ)
        lz = self->minZ;
    if (!(hz <= self->maxZ))
        hz = self->maxZ;
    hx = hx - self->minX;
    lx = lx - self->minX;
    lz = lz - self->minZ;
    hz = hz - self->minZ;
    if (hx < 0.0f || !(lx <= self->sizeX) || hz < 0.0f || !(lz <= self->sizeZ))
        return 0;
    lx = lx * self->scale;
    lz = lz * self->scale;
    hx = hx * self->scale;
    hz = hz * self->scale;
    FTOI_STORE_S(x0, lx);
    FTOI_STORE_S(z0, lz);
    FTOI_STORE_S(x1, hx);
    FTOI_STORE_S(z1, hz);
    x1++;
    z1++;
    dx = x1 - x0;
    dz = z1 - z0;
    for (level = 0; !(self->depth < level); level++) {
        if (!(dx < self->levelSize[level]) || !(dz < self->levelSize[level]))
            break;
    }
    if (self->depth < level)
        level = self->depth;
    size = self->levelSize[level];
    mask = ~(size - 1);
    x0 &= mask;
    x1 &= mask;
    z0 &= mask;
    z1 &= mask;
    if ((x1 - x0 > size || z1 - z0 > size) && level != 0) {
        size += size;
        level--;
        mask = ~(size - 1);
        x0 &= mask;
        x1 &= mask;
        z0 &= mask;
        z1 &= mask;
    }
    quads = 0x10;
    if (z1 != z0)
        quads |= 0x20;
    if (x1 != x0)
        quads |= 0x40;
    if ((quads & 0x60) == 0x60)
        quads |= 0x80;
    if (!(x0 < 0x8000))
        x0 = 0x7fff;
    if (!(z0 < 0x8000))
        z0 = 0x7fff;
    return level | (quads | ((x0 << 17) | (z0 << 5)));
}

/* 0x00162060 (944 B) vtable slot 7: enters obj under each quadrant of key
   (creating the nodes on the way; a leaf grows its children array first)
   and widens the height range of every node passed by the box's y extent
   (none without center and half). obj's search stamp is cleared. */
void QuadTree_Insert(QuadTree *self, void *obj, u32 key, const Vec4 *center, const Vec4 *half)
{
    float lo = 3.4028235e38f;                   /* FLT_MAX */
    float hi = -3.4028235e38f;
    QuadTreeNode *child, *parent;
    s32   j, ci;
    s32   level, q, bit, kx, kz, ox, oz, step, i, mask, prevCi;
    QuadTreeNode *node;
    s32   b2, q2, kx2, kz2;

    if (center != NULL && half != NULL) {
        lo = center->y - half->y;
        hi = center->y + half->y;
    }
    if (key == 0)
        return;
    if (BIT_OF(self->flags, 0, 0))
        QT_CALL(self, QT_SLOT_END_SEARCH, void (*)(QuadTree *))(self);
    self->objectCount++;
    level = key & 0xf;
    kx = (key & 0xfff00000) >> 17;
    kz = (key & 0x000fff00) >> 5;
    g_quadtreeCtx = self;
    *(u16 *)obj = 0;
    step = self->levelSize[level];
    for (q = 0, bit = 0x10; q < 4; q++, bit <<= 1) {
        if (!(key & (b2 = bit)))
            continue;
        node = self->root;
        parent = NULL;
        if (lo <= hi)
            GrowHeight(self->root, lo, hi);
        ox = (kx2 = kx) + (((q2 = q) & 2) ? step : 0);
        oz = (kz2 = kz) + ((q & 1) ? step : 0);
        for (j = 0, mask = 0x4000; j <= level; j++, mask >>= 1) {
            ci = ((ox & mask) != 0) << 1;
            ci += (oz & mask) != 0;
            if (node->children != NULL) {
                child = node->children[ci];
            } else {
                if (!(node != self->root))
        {
                    node = self->root = QuadTreeNode_AllocChildren(node);
                }
    else
        {
                    node = QuadTreeNode_AllocChildren(node);
                }
                if (parent != NULL)
                    parent->children[prevCi] = node;
                child = NULL;
            }
            if (child == NULL) {
                child = QT_CALL(self, QT_SLOT_CREATE_NODE, QuadTreeNode *(*)(QuadTree *))(self);
                node->children[ci] = child;
            }
            if (lo <= hi)
                GrowHeight(child, lo, hi);
            parent = node;
            prevCi = ci;
            node = child;
        }
        QuadTreeNode_AddItem(child, obj);
    }
}

/* 0x00162410 (480 B, missing from the catalog) vtable slot 8: widens the
   height ranges along key's paths by the box's y extent. Without center
   and half the range is left uninitialized (as in the original); the
   nodes on the paths must exist. */
void QuadTree_UpdateHeight(QuadTree *self, void *obj, u32 key, const Vec4 *center,
                           const Vec4 *half)
{
    float lo, hi;
    s32   ci, i, step, bit, q, level, kx, kz, mask, ox, oz;
    QuadTreeNode *node;

    if (center != NULL && half != NULL) {
        lo = center->y - half->y;
        hi = center->y + half->y;
    }
    if (!(key == 0 || !(lo <= hi))) {
        level = key & 0xf;
        kx = (key & 0xfff00000) >> 17;
        kz = (key & 0x000fff00) >> 5;
        step = self->levelSize[level];
        for (q = 0, bit = 0x10; q < 4; q++, bit <<= 1) {
            if (!(key & bit))
                continue;
            node = self->root;
            if (lo <= hi)
                GrowHeight(self->root, lo, hi);
            ox = kx + ((q & 2) ? step : 0);
            oz = kz + ((q & 1) ? step : 0);
            for (i = 0, mask = 0x4000; i <= level; i++, mask >>= 1) {
                ci = ((ox & mask) != 0) << 1;
                ci += (oz & mask) != 0;
                if (node->children == NULL)
                    break;
                node = node->children[ci];
                if (lo <= hi)
                    GrowHeight(node, lo, hi);
            }
        }
    }
}

/* 0x001625f0 (520 B) vtable slot 9: takes obj out of key's nodes; a node
   left unused is deleted */
void QuadTree_Remove(QuadTree *self, void *obj, u32 key)
{
    QuadTreeNode *node, *parent;
    s32   ci, bit, j, step;
    s32   level, kx, kz, i, mask, ox, oz;
    int   found;

    if (key == 0)
        return;
    if (self->flags & 1)
        QT_CALL(self, QT_SLOT_END_SEARCH, void (*)(QuadTree *))(self);
    self->objectCount--;
    level = key & 0xf;
    kx = (key & 0xfff00000) >> 17;
    kz = (key & 0x000fff00) >> 5;
    g_quadtreeCtx = self;
    step = self->levelSize[level];
    for (j = 0, bit = 0x10; j < 4; j++, bit <<= 1) {
        if (!(key & bit))
            continue;
        node = self->root;
        parent = NULL;
        ox = kx + ((j & 2) ? step : 0);
        oz = kz + ((j & 1) ? step : 0);
        found = 1;
        for (i = 0, mask = 0x4000; i <= level; i++, mask >>= 1) {
            ci = ((ox & mask) != 0) << 1;
            ci += (oz & mask) != 0;
            parent = node;
            if (!(parent->children == NULL))
                node = parent->children[ci];
            else
                node = NULL;
            if (node == NULL) {
                found = 0;
                break;
            }
        }
        if (found && QuadTreeNode_RemoveItem(node, obj) == 0) {
            if (node != NULL)                               /* delete node (virtual) */
                VIRTUAL_CALL(node, vptr, QTN_SLOT_DTOR, void (*)(QuadTreeNode *, short))(node, 1);
            if (parent != NULL)
                parent->children[ci] = NULL;
        }
    }
}

/* 0x00162800 (64 B, missing from the catalog) QuadTreeNode::QuadTreeNode:
   empty height range */
QuadTreeNode *QuadTreeNode_ctor(QuadTreeNode *self)
{
    self->vptr = QuadTreeNode_vtable;
    self->items = NULL;
    self->children = NULL;
    g_quadtreeCtx->nodeCount++;
    self->centerY = 0.0f;
    *(u32 *)&self->halfY = 0xff7fffff;                      /* -FLT_MAX */
    return self;
}

/* 0x00162840 (284 B, missing from the catalog) QuadTreeNode::~QuadTreeNode
   (vtable slot 0): deletes the children; the item blocks go back to the
   pool unless the whole tree is being destroyed */
QuadTreeNode *QuadTreeNode_dtor(QuadTreeNode *self, short flag)
{
    QuadItems *next;
    QuadTreeNode *child;
    s32           i;
    QuadItems *rec;

    if (self != NULL) {
        self->vptr = QuadTreeNode_vtable;
        rec = self->items;
        if (self->children != NULL) {
            for (i = 0; i < 4; i++) {
                child = self->children[i];
                if (child != NULL && child != NULL)         /* delete child (virtual) */
                    VIRTUAL_CALL(child, vptr, QTN_SLOT_DTOR, void (*)(QuadTreeNode *, short))(child, 1);
            }
        }
        if (!(SBIT_OF(g_quadtreeCtx->flagsA0, 0, 0))) {
            while (rec != NULL) {
                next = rec->next;
                NodePool_Free(g_quadtreeCtx->itemPool, rec);
                rec = next;
            }
        }
        g_quadtreeCtx->nodeCount--;
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00162960 (204 B, missing from the catalog) puts obj in the first free
   slot of the node's item blocks, or in a new block at the end */
void QuadTreeNode_AddItem(QuadTreeNode *self, void *obj)
{
    QuadItems *rec, *last;
    s32        i;

    for (rec = self->items; rec != NULL; rec = rec->next) {
        for (i = 0; i < 4; i++) {
            if (rec->objs[i] == NULL) {
                rec->objs[i] = obj;
                return;
            }
        }
        last = rec;
    }
    rec = (QuadItems *)NodePool_Alloc(g_quadtreeCtx->itemPool);
    memset(rec, 0, sizeof(QuadItems));
    rec->objs[0] = obj;
    if (self->items == NULL)
        self->items = rec;
    else
        last->next = rec;
}

/* 0x00162a30 (324 B) takes obj out of the node's item blocks, freeing the
   blocks it leaves empty (the walk then reads the freed block's next, as
   in the original); nonzero while the node still holds items or
   children */
int QuadTreeNode_RemoveItem(QuadTreeNode *self, void *obj)
{
    QuadItems *rec, *prev;

    rec = self->items;
    while (rec != NULL) {
        int found;
        int empty;
        s32        i;

        empty = 1;
        found = 0;
        for (i = 0; i < 4; i++) {
            if (rec->objs[i] == obj) {
                rec->objs[i] = NULL;
                found = 1;
            } else if (rec->objs[i] != NULL) {
                empty = 0;
            }
        }
        if (empty) {
            if (rec == self->items)
                self->items = rec->next;
            else
                prev->next = rec->next;
            NodePool_Free(g_quadtreeCtx->itemPool, rec);
        }
        prev = rec;
        if (found)
            break;
        rec = rec->next;
    }
    if (self->items == NULL &&
        (self->children == NULL ||
         (self->children[0] == NULL && self->children[1] == NULL && self->children[2] == NULL &&
            self->children[3] == NULL)))
        return 0;
    return 1;
}

static inline int QuadTree_BeginArea_In(QuadTree *self, const Vec4 *center, const Vec4 *half, Vec4 *outMin,
                       Vec4 *outMax)
{
    float mz, cz, h_z, mx, cx, h_x, t, zero, hz, hx, lz, lx;
    s32   r[4];                                 /* lo x, lo z, hi x, hi z */
    s32   mask;
    QuadTreeNode *root;

    cx = center->x;
    h_x = half->x;
    mx = self->minX;
    lx = (cx - h_x) - mx;
    hx = (cx + h_x) - mx;
    cz = center->z;
    h_z = half->z;
    mz = self->minZ;
    lz = (cz - h_z) - mz;
    hz = (cz + h_z) - mz;
    if (hx < lx) {
        t = hx;
        hx = lx;
        lx = t;
    }
    if (hz < lz) {
        t = hz;
        hz = lz;
        lz = t;
    }
    zero = 0.0f;
    if (hx < zero || !(lx <= self->sizeX) || hz < zero || !(lz <= self->sizeZ))
        return 0;
    lx = lx * self->scale;
    lz = lz * self->scale;
    hx = hx * self->scale;
    hz = hz * self->scale;
    FTOI_STORE(r[0], lx);
    FTOI_STORE(r[1], lz);
    FTOI_STORE(r[2], hx);
    FTOI_STORE(r[3], hz);
    mask = 0xffffffff - (self->minCellCells - 1);
    r[0] &= mask;
    r[1] &= mask;
    r[2] = (self->minCellCells - 1) + (r[2] & mask);
    r[3] = (self->minCellCells - 1) + (r[3] & mask);
    if (outMin != NULL) {
        outMin->x = (float)r[0] * g_quadtreeCellSize;
        *(u32 *)&outMin->y = 0xff7fffff;                    /* -FLT_MAX */
        outMin->z = (float)r[1] * g_quadtreeCellSize;
    }
    if (outMax != NULL) {
        outMax->x = (float)r[2] * g_quadtreeCellSize;
        *(u32 *)&outMax->y = 0x7f7fffff;                    /* FLT_MAX */
        outMax->z = (float)r[3] * g_quadtreeCellSize;
    }
    if (self->flags & 1) {
        if (r[0] == self->areaRect[0] && r[2] == self->areaRect[2] &&
            r[1] == self->areaRect[1] && r[3] == self->areaRect[3]) {
            QT_CALL(self, QT_SLOT_RESTART, void (*)(QuadTree *))(self);
            return 1;
        }
        QT_CALL(self, QT_SLOT_END_SEARCH, void (*)(QuadTree *))(self);
    }
    self->results = NULL;
    BIT_OF(self->flags, 0, 0) = 1;
    self->searchStamp++;
    self->areaRect[0] = r[0];
    self->areaRect[1] = r[1];
    self->areaRect[2] = r[2];
    self->areaRect[3] = r[3];
    g_quadtreeCtx = self;
    self->areaCursor = NULL;
    self->areaItems = NULL;
    self->areaIndex = 0;
    self->field_b4 = 0;
    if ((root = self->root) != NULL)
        self->areaCursor = QuadTreeNode_GatherInRect(root, self->areaCursor, r[0], r[1], r[2],
                                                     r[3], 0, 0, 0x4000, self->minCellCells);
    self->areaHead = self->areaCursor;
    return 1;
}

/* 0x00162b80 (836 B) vtable slot 10: starts an area search over the box
   (center, half extents; height ignored), widened to whole deepest cells.
   outMin/outMax (either may be NULL) get that area relative to the
   tree's corner, over the full height range. The nodes holding items in
   it are listed for NextObject, unless the held area search covers the
   same cells (it only restarts). 0 outside the tree. */
int QuadTree_BeginArea(QuadTree *self, const Vec4 *center, const Vec4 *half, Vec4 *outMin,
                       Vec4 *outMax)
{
    return QuadTree_BeginArea_In(self, center, half, outMin, outMax);
}

/* 0x00162ed0 (428 B) pushes a record onto list for each node holding items
   in the cell rect lx..hx, lz..hz, each after its children (the children
   of cells inside the rect whole through GatherAll). x0/z0 is the node's
   corner, size its children's cell size; below minSize the children are
   not visited. Returns the new head. */
QuadResult *QuadTreeNode_GatherInRect(QuadTreeNode *self, QuadResult *list, s32 lx, s32 lz,
                                      s32 hx, s32 hz, s32 x0, s32 z0, s32 size, s32 minSize)
{
    QuadTreeNode *child;
    QuadResult   *rec;
    s32           q, cx, cz;
    s32           ex, ez;

    if (!(size < minSize)) {
        for (q = 0; q < 4; q++) {
            if (self->children == NULL || (child = self->children[q]) == NULL)
                continue;
            cx = x0 + ((q & 2) ? size : 0);
            cz = z0 + ((q & 1) ? size : 0);
            ex = cx + size;
            ez = cz + size;
            if (lx > ex || hx < cx || lz > ez || hz < cz)
                continue;                                   /* outside */
            if (cx >= lx && ex <= hx && cz >= lz && ez <= hz)
                list = QuadTreeNode_GatherAll(child, list);
            else
                list = QuadTreeNode_GatherInRect(child, list, lx, lz, hx, hz, cx, cz, size >> 1,
                                                 minSize);
        }
    }
    if (self->items != NULL) {
        rec = (QuadResult *)NodePool_Alloc(g_quadtreeCtx->resultPool);
        rec->node = self;
        rec->next = list;
        return rec;
    }
    return list;
}

/* 0x00163080 (160 B) GatherInRect for a whole subtree */
QuadResult *QuadTreeNode_GatherAll(QuadTreeNode *self, QuadResult *list)
{
    QuadResult *rec;
    s32         q;

    for (q = 0; q < 4; q++) {
        if (self->children != NULL && self->children[q] != NULL)
            list = QuadTreeNode_GatherAll(self->children[q], list);
    }
    if (self->items != NULL) {
        rec = (QuadResult *)NodePool_Alloc(g_quadtreeCtx->resultPool);
        rec->node = self;
        rec->next = list;
        return rec;
    }
    return list;
}

/* 0x00163120 (220 B, missing from the catalog) vtable slot 12: the area search's next object not
   returned yet (it gets the search's stamp); NULL at the end, or without
   a held area search */
void *QuadTree_NextObject(QuadTree *self)
{
    void *obj;

    if (!(self->flags & 1))
        return NULL;
    if (self->results != NULL)                  /* a Query's results are held */
        return NULL;
    g_quadtreeCtx = self;
    while (self->areaCursor != NULL) {
        if (self->areaItems == NULL)
            self->areaItems = self->areaCursor->node->items;
        while (self->areaItems != NULL) {
            while (self->areaIndex < 4) {
                obj = self->areaItems->objs[self->areaIndex++];
                if (obj != NULL && self->searchStamp != *(u16 *)obj) {
                    *(u16 *)obj = self->searchStamp;
                    return obj;
                }
            }
            self->areaIndex = 0;
            self->areaItems = self->areaItems->next;
        }
        self->areaCursor = self->areaCursor->next;
    }
    return NULL;
}

/* 0x00163200 (752 B) vtable slot 11: collects the objects in the box
   (center, half extents; height ignored), each once. With resultsOut the
   tree's own buffer takes up to objectCount of them and is held
   (*resultsOut gets it); otherwise buffer takes up to *count (resultCount
   is not reset then, as in the original). *count gets resultCount. 0
   outside the tree, or with neither resultsOut nor buffer, or without
   count. */
int QuadTree_Query(QuadTree *self, const Vec4 *center, const Vec4 *half, s32 *count,
                   void ***resultsOut, void **buffer)
{
    float lx, hx, lz, hz, t;
    s32   x0, z0, x1, z1;                       /* the corners' cells */

    lx = (center->x - half->x) - self->minX;
    hx = (center->x + half->x) - self->minX;
    lz = (center->z - half->z) - self->minZ;
    hz = (center->z + half->z) - self->minZ;
    if (hx < lx) {
        t = hx;
        hx = lx;
        lx = t;
    }
    if (hz < lz) {
        t = hz;
        hz = lz;
        lz = t;
    }
    if (hx < 0.0f || !(lx <= self->sizeX) || hz < 0.0f || !(lz <= self->sizeZ))
        return 0;
    if (resultsOut == NULL && buffer == NULL)
        return 0;
    if (count == NULL)
        return 0;
    if (self->flags & 1)
        QT_CALL(self, QT_SLOT_END_SEARCH, void (*)(QuadTree *))(self);
    self->searchStamp++;
    if (resultsOut != NULL) {
        if (self->ownCapacity < self->objectCount) {
            if (self->ownBuffer != NULL)
                Mem_Free(self->ownBuffer, kFile, 1249);
            self->ownBuffer = NULL;
        }
        if (self->ownBuffer == NULL) {
            self->ownBuffer = (void **)Mem_AllocTemp(self->objectCount * 4, kFile, 1253);
            self->ownCapacity = self->objectCount;
        }
        self->resultCount = 0;
        self->resultCapacity = self->objectCount;
        self->results = self->ownBuffer;
        *resultsOut = self->results;
        BIT_OF(self->flags, 0, 0) = 1;
    } else if (buffer != NULL) {
        self->resultCapacity = *count;
        self->results = buffer;
        BIT_OF(self->flags, 0, 0) = 0;
    }
    g_quadtreeCtx = self;
    lx = lx * self->scale;
    lz = lz * self->scale;
    hx = hx * self->scale;
    hz = hz * self->scale;
    FTOI_STORE_S(x0, lx);
    FTOI_STORE_S(z0, lz);
    FTOI_STORE_S(x1, hx);
    FTOI_STORE_S(z1, hz);
    if (self->root != NULL)
        QuadTreeNode_CollectInRect(self->root, x0, z0, x1, z1, 0, 0, 0x4000,
                                   self->minCellCells);
    *count = self->resultCount;
    return 1;
}

/* 0x001634f0 (376 B) adds the objects of the nodes in the cell rect lx..hx,
   lz..hz to the results, children first (cells inside it whole through
   CollectAll); x0/z0, size and minSize as in GatherInRect */
void QuadTreeNode_CollectInRect(QuadTreeNode *self, s32 lx, s32 lz, s32 hx, s32 hz, s32 x0,
                                s32 z0, s32 size, s32 minSize)
{
    QuadTreeNode *child;
    s32           q, cx, cz, ex, ez;

    if (!(size < minSize)) {
        for (q = 0; q < 4; q++) {
            if (self->children == NULL || (child = self->children[q]) == NULL)
                continue;
            cx = x0 + ((q & 2) ? size : 0);
            cz = z0 + ((q & 1) ? size : 0);
            ex = cx + size;
            ez = cz + size;
            if (lx > ex || hx < cx || lz > ez || hz < cz)
                continue;                                   /* outside */
            if (cx >= lx && ex <= hx && cz >= lz && ez <= hz)
                QuadTreeNode_CollectAll(child);
            else
                QuadTreeNode_CollectInRect(child, lx, lz, hx, hz, cx, cz, size >> 1, minSize);
        }
    }
    QuadTree_CollectItems(g_quadtreeCtx, self->items);
}

/* 0x00163670 (128 B) CollectInRect for a whole subtree */
void QuadTreeNode_CollectAll(QuadTreeNode *self)
{
    s32 q;

    for (q = 0; q < 4; q++) {
        if (self->children != NULL && self->children[q] != NULL)
            QuadTreeNode_CollectAll(self->children[q]);
    }
    QuadTree_CollectItems(g_quadtreeCtx, self->items);
}

/* 0x001636f0 (144 B) appends the objects of an item list not stamped yet
   to the results (stamping them), until the results are full */
void QuadTree_CollectItems(QuadTree *self, QuadItems *items)
{
    void *obj;
    s32   i;

    for (; items != NULL; items = items->next) {
        for (i = 0; i < 4; i++) {
            obj = items->objs[i];
            if (obj != NULL && self->searchStamp != *(u16 *)obj) {
                *(u16 *)obj = self->searchStamp;
                self->results[self->resultCount++] = obj;
                if (!(self->resultCount < self->resultCapacity))
                    return;
            }
        }
    }
}

/* 0x00163780 (32 B, missing from the catalog) vtable slot 13: NextObject
   starts the held area search over (the item block in progress is kept, as
   in the original) */
void QuadTree_Restart(QuadTree *self)
{
    self->areaCursor = self->areaHead;
    self->areaIndex = 0;
    self->field_b4 = 0;
    self->searchStamp++;
}

/* 0x001637a0 (112 B) vtable slot 14: drops the held search: its result
   records go back to the pool */
void QuadTree_EndSearch(QuadTree *self)
{
    if (self->flags & 1) {
        NodePool_Reset(self->resultPool);
        self->areaHead = NULL;
        self->areaCursor = NULL;
        self->areaIndex = 0;
        self->field_b4 = 0;
        self->areaRect[0] = (s32)0x80000000;
        self->areaRect[1] = (s32)0x80000000;
        self->areaRect[2] = (s32)0x80000000;
        self->areaRect[3] = (s32)0x80000000;
        BIT_OF(self->flags, 0, 0) = 0;
    }
}

/* one child of BuildList, through its vtable */
#define BUILD_CHILD(c, cx, cz)     if ((child = (c)) != NULL)         tail = QT_CALL(child, QTN_SLOT_BUILD_LIST,                        QuadResult *(*)(QuadTreeNode *, s32, s32, QuadResult *, s32, s32, s32))(             child, vx, vz, tail, cx, cz, size >> 1)

/* 0x00163810 (1044 B) QuadTreeNode vtable slot 1: appends records for the
   subtree's nodes holding items after tail, the children farthest from
   the cell (vx, vz) first and each node after its children (back to
   front). x0/z0 is the node's corner, size its children's cell size.
   Returns the new tail. */
QuadResult *QuadTreeNode_BuildList(QuadTreeNode *self, s32 vx, s32 vz, QuadResult *tail, s32 x0,
                                   s32 z0, s32 size)
{
    s32         xm = x0 + size;
    s32         zm = z0 + size;
    QuadResult *rec;
    QuadTreeNode *child;

    if (self->children != NULL) {
        if (!(vx < xm)) {
            if (!(vz < zm)) {
                BUILD_CHILD(self->children[0], x0, z0);
                BUILD_CHILD(self->children[1], x0, zm);
                BUILD_CHILD(self->children[2], xm, z0);
                BUILD_CHILD(self->children[3], xm, zm);
            } else {
                BUILD_CHILD(self->children[1], x0, zm);
                BUILD_CHILD(self->children[0], x0, z0);
                BUILD_CHILD(self->children[3], xm, zm);
                BUILD_CHILD(self->children[2], xm, z0);
            }
        } else if (!(vz < zm)) {
            BUILD_CHILD(self->children[2], xm, z0);
            BUILD_CHILD(self->children[3], xm, zm);
            BUILD_CHILD(self->children[0], x0, z0);
            BUILD_CHILD(self->children[1], x0, zm);
        } else {
            BUILD_CHILD(self->children[3], xm, zm);
            BUILD_CHILD(self->children[2], xm, z0);
            BUILD_CHILD(self->children[1], x0, zm);
            BUILD_CHILD(self->children[0], x0, z0);
        }
    }
    if (self->items != NULL) {
        rec = (QuadResult *)NodePool_Alloc(g_quadtreeCtx->resultPool);
        if (tail != NULL)
            tail->next = rec;
        rec->next = NULL;
        rec->node = self;
        return rec;
    }
    return tail;
}

/* one child of AddAll, through its vtable (inlined) */
static inline void AddChild(QuadTreeNode *child, s32 vx, s32 vz, s32 cx, s32 cz, s32 size)
{
    if (child != NULL)
        QT_CALL(child, QTN_SLOT_ADD_ALL, void (*)(QuadTreeNode *, s32, s32, s32, s32, s32))(
            child, vx, vz, cx, cz, size);
}

/* 0x00163c30 (904 B) QuadTreeNode vtable slot 2: adds the subtree's objects
   to the results in BuildList's order (back to front) */
void QuadTreeNode_AddAll(QuadTreeNode *self, s32 vx, s32 vz, s32 x0, s32 z0, s32 size)
{
    s32 xm = x0 + size;
    s32 zm = z0 + size;

    if (self->children != NULL) {
        if (!(vx < xm)) {
            if (!(vz < zm)) {
                AddChild(self->children[0], vx, vz, x0, z0, size >> 1);
                AddChild(self->children[1], vx, vz, x0, zm, size >> 1);
                AddChild(self->children[2], vx, vz, xm, z0, size >> 1);
                AddChild(self->children[3], vx, vz, xm, zm, size >> 1);
            } else {
                AddChild(self->children[1], vx, vz, x0, zm, size >> 1);
                AddChild(self->children[0], vx, vz, x0, z0, size >> 1);
                AddChild(self->children[3], vx, vz, xm, zm, size >> 1);
                AddChild(self->children[2], vx, vz, xm, z0, size >> 1);
            }
        } else if (!(vz < zm)) {
            AddChild(self->children[2], vx, vz, xm, z0, size >> 1);
            AddChild(self->children[3], vx, vz, xm, zm, size >> 1);
            AddChild(self->children[0], vx, vz, x0, z0, size >> 1);
            AddChild(self->children[1], vx, vz, x0, zm, size >> 1);
        } else {
            AddChild(self->children[3], vx, vz, xm, zm, size >> 1);
            AddChild(self->children[2], vx, vz, xm, z0, size >> 1);
            AddChild(self->children[1], vx, vz, x0, zm, size >> 1);
            AddChild(self->children[0], vx, vz, x0, z0, size >> 1);
        }
    }
    QuadTree_AddItems(g_quadtreeCtx, self->items, 0);
}

/* 0x00163fc0 (80 B) a leaf's room for children: the node grows to 0x24 B
   (it may move) and the four child pointers follow it, cleared */
QuadTreeNode *QuadTreeNode_AllocChildren(QuadTreeNode *self)
{
    QuadTreeNode *node = (QuadTreeNode *)Mem_Realloc(self, 0x24, kFile, 1759);

    node->children = (QuadTreeNode **)((u8 *)node + 0x14);
    node->children[0] = NULL;
    node->children[1] = NULL;
    node->children[2] = NULL;
    node->children[3] = NULL;
    return node;
}

/* 0x00164010 (152 B) appends the objects of an item list not stamped yet
   to the results (stamping them; with tag they go in with bit 0 set),
   while there is room */
void QuadTree_AddItems(QuadTree *self, QuadItems *items, s32 tag)
{
    void  *obj;
    void **slot;
    s32    i;

    for (; items != NULL; items = items->next) {
        slot = items->objs;
        for (i = 0; i < 4; i++) {
            if (!(self->resultCount < self->resultCapacity))
                return;
            obj = *slot++;
            if (obj != NULL && self->searchStamp != *(u16 *)obj) {
                *(u16 *)obj = self->searchStamp;
                if (tag)
                    obj = (u8 *)obj + 1;
                self->results[self->resultCount++] = obj;
            }
        }
    }
}

/* 0x001640b0 (8 B, missing from the catalog) SearchMethod vtable slot 15,
   the empty default VisibilityQuadTree's Cull replaces (emitted here) */
void SearchMethod_Cull(QuadTree *self)
{
}

/* 0x001640c0 (8 B, missing from the catalog) SearchMethod vtable slot 16,
   the empty default VisibilityQuadTree's Render replaces (emitted here) */
void SearchMethod_Draw(QuadTree *self)
{
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *QuadTreeNode_typeinfo[2] = { "QuadTreeNode", 0 };        /* 0x0041fbd8 */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041fc00 */
static const void *SearchMethod_typeinfo_bases[] = {         /* 0x0041fc18 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *SearchMethod_typeinfo[2] = { "SearchMethod", SearchMethod_typeinfo_bases };        /* 0x0041fc28 */
static const void *QuadTree_typeinfo_bases[] = {             /* 0x0041fc30 */
    (void *)BaseObject_typeinfo, 0, (void *)SearchMethod_typeinfo, 0, 0, 0,
};
static const void *QuadTree_typeinfo[2] = { "QuadTree", QuadTree_typeinfo_bases };            /* 0x0041fc48 */
s64 BaseObject_RefCount(struct BaseObject *);
void *QuadTreeNode_vtable[] = {               /* 0x00452d50 */
    (void *)QuadTreeNode_typeinfo, 0, (void *)QuadTreeNode_dtor, (void *)QuadTreeNode_BuildList,
    (void *)QuadTreeNode_AddAll,
};
void *QuadTree_vtable[] = {                   /* 0x00452d70 */
    (void *)QuadTree_typeinfo, 0, (void *)QuadTree_dtor, (void *)BaseObject_AddRef,
    (void *)BaseObject_Release, (void *)BaseObject_RefCount, (void *)QuadTree_KeyForPoint,
    (void *)QuadTree_KeyForXYZ, (void *)QuadTree_KeyForBox, (void *)QuadTree_Insert,
    (void *)QuadTree_UpdateHeight, (void *)QuadTree_Remove, (void *)QuadTree_BeginArea,
    (void *)QuadTree_Query, (void *)QuadTree_NextObject, (void *)QuadTree_Restart, (void *)QuadTree_EndSearch,
    (void *)SearchMethod_Cull, (void *)SearchMethod_Draw, (void *)QuadTree_CreateNode,
};

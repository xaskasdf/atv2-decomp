/* GridNode.cpp - curated reconstruction of the code at 0x132120-0x13632f
 * (no asserts; named by its typeinfo): the terrain grid tree's work per
 * frame - walking the nodes in view, refining each leaf patch's vertices
 * by level (a vertex switched on or off switches the two it depends on,
 * and the edges it shares with the neighbours) and queueing the patches
 * to draw with their texture level - and its queries. See
 * curated/grid_node.h. Griddraw.cpp ends before it; HiResMeter.cpp
 * follows at 0x136330.
 *
 * Part 1 (0x132120-0x133d1f): Prepare, the walk, the level of detail and
 * the vertex refinement.
 * Part 2 (0x133d20-0x13632f): the dtor and the queries - GetCorners,
 * Intersect (slot 1) and Collect (slot 2), which cut a segment at the
 * grid lines and hand each piece to the child under it, and Find.
 *
 * Checked against the disassembly (the queries' segment cutting and
 * triangle tests from the readable dump's control flow, spot-checked).
 */
#include "curated/vu0.h"
#include "curated/game_object.h"
#include "curated/grid_node.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/psx_render.h"         /* Mem_*, memcpy, g_renderer, PSXTexMap */
#include "curated/v4.h"                 /* V4: the vector class */

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x0047a740 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x0047a750 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x0047a760 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x0047a770 (not used) */

extern void  Math_LineTrianglePlane(const Vec4 *p0, const Vec4 *p1, const Vec4 *a, const Vec4 *b, const Vec4 *c,
                                    Vec4 *out);                                 /* 0x0013bc50 */

extern int   Culler_TestBox(void *self, const void *planes, const Vec4 *center, const Vec4 *half,
                            s32 *partial);                                      /* 0x0016f030 */
extern float GridNode_ViewDistance(GridNode *self);                             /* 0x00131ec0 */
extern float GridNode_LodDistance(GridNode *self, u32 flags);                   /* 0x00131a10 */
extern int   GridNode_CanDropVertex(GridNode *self, s32 x, s32 z, s32 v);        /* 0x00131ff0 */
extern float TexImage_LodForSize(PSXTexMap *image, float size);                 /* 0x001c78e0 */
extern void *g_culler;                          /* 0x00404dd8 */
extern u8   *g_scratchpad;                      /* 0x00404808: 0x70000000 */
extern GridVertex g_gridVertex[GRID_VERTS];     /* 0x004782a0 */

#define TERRAIN_FORMAT_TR2      1

int   GridNode_Walk(GridNode *self, s64 file, const void *view, const Vec4 *center,
                    const Vec4 *half, s32 x, s32 z, s32 size, s32 depth, s32 path, u32 flags);
void  GridNode_SetLod(GridNode *self, float dist);
void  GridNode_TouchTexture(GridNode *self);
void  GridNode_Update(GridNode *self, s64 file, const void *view, s32 recurse, u32 flags);
void  GridNode_Refine(GridNode *self);
void  GridNode_UpdateVertex(GridNode *self, s32 v);
void  GridNode_SetVertex(GridNode *self, s32 x, s32 z, u32 on);
void  GridNode_RefVertex(GridNode *self, s32 x, s32 z, u32 on, u32 bit, s32 noProp);
s32   GridNode_CheckVertex(GridNode *self, s32 x, s32 z);
void  GridNode_ShareVertex(GridNode *self, s32 x, s32 z, u32 on, u32 bit, const void *h,
                           s32 depth);
void  GridNode_PropagateEdge(GridNode *parent, GridNode *child, s32 x, s32 z, u32 on, u32 bit,
                             const void *h);

/* Terrain's per-vertex stamps (+0xdc, 0x121 words, in its padding) and
   refine count (field_560) */
#define VERT_STAMP(t, v)        (((s32 *)((u8 *)(t) + 0xdc))[v])
#define REFINE_COUNT(t)         ((t)->field_560)
#define PATCH_STAMP(t)          ((t)->field_a8[12])         /* +0xd8 */

/* queued to draw, when there is room (inlined) */
static inline void GridNode_Queue(GridNode *self)
{
    s32 *count;
    Terrain *t = self->terrain;
    s32 n;

    count = &t->field_c50;
    n = *count;
    if (!(n < GRID_MAX_DRAWN))
        return;
    *count = n + 1;
    ((GridNode **)t->scratch)[n] = self;
    self->shadowed = 0;
    self->level = self->terrain->field_d60;
}

/* the patch's flags: changed, drawn whole or not (inlined) */
#define GridPatch_SetWhole(p, whole) \
    do { \
    BIT_OF((p)->flags, 0, 0) = (whole); \
    BIT_OF((p)->flags, 0, 1) = 1; \
    } while (0)

/* 0x00132120 (192 B) the tree made ready to draw from view (changed not
   read): the "TRN" format's level errors copied to the scratchpad, the drawn list
   emptied, the nodes in view walked */
void GridNode_Prepare(GridNode *self, s64 file, const void *view, s32 changed)
{
    if (self->terrain->format == 0) {
        memcpy(g_scratchpad, g_gridLevelError, 0x200);
        PATCH_STAMP(self->terrain)++;
    }
    self->terrain->field_c50 = 0;
    static s32 s_unused = -1;                           /* 0x0047a738, guarded */

    (void)s_unused;
    GridNode_Walk(self, file, view, &self->center, &self->half, 0, 0, GRID_SIDE, 0, 0, 0);
}

/* 0x001321e0 (988 B) the size x size children from (x, z) in the box
   center/half: culled as a whole, then by quarters down to single
   children (a child with its own children walked in turn); the ones
   wholly in view updated without more tests */
int GridNode_Walk(GridNode *self, s64 file, const void *view, const Vec4 *center,
                  const Vec4 *half, s32 x, s32 z, s32 size, s32 depth, s32 path, u32 flags)
{
    Vec4 qh, qc;
    s32 visible, clip, clip2, i, j;

    if (!(size <= 1)) {
        visible = Culler_TestBox(g_culler, view, center, half, &clip);
        if (size == GRID_SIDE && visible) {
            self->clip = clip;
            GridNode_Update(self, file, view, 0, flags);
        }
    } else {
        visible = 1;
        clip = 0x3f;
    }
    if (visible) {
        if (clip == 0) {
            for (j = 0; j < size; j++) {
                for (i = 0; i < size; i++) {
                    GridNode *ch = self->children[(s32)(j + z) * GRID_SIDE + (i + x)];
                    if (ch != NULL) {
                        ch->clip = 0;
                        GridNode_Update(ch, file, view, 1, flags);
                    }
                }
            }
        } else {
            size >>= 1;
            if (size != 0) {
                VU0_SET_DEFAULT(&qh);
                qh.x = half->x / 2.0f;
                qh.y = half->y;
                qh.z = half->z / 2.0f;
                VU0_SET_DEFAULT(&qc);
                qc.x = center->x - qh.x;
                qc.y = center->y;
                qc.z = center->z - qh.z;
                GridNode_Walk(self, file, view, &qc, &qh, x, z, size, depth + 1, path << 2, flags);
                qc.x += half->x;
                GridNode_Walk(self, file, view, &qc, &qh, x + size, z, size, depth + 1, (path << 2) + 1,
                              flags);
                qc.z += half->z;
                GridNode_Walk(self, file, view, &qc, &qh, x + size, z + size, size, depth + 1,
                              (path << 2) + 3, flags);
                qc.x -= half->x;
                GridNode_Walk(self, file, view, &qc, &qh, x, z + size, size, depth + 1, (path << 2) + 2,
                              flags);
            } else {
                self = self->children[z * GRID_SIDE + x];
                if (self != NULL) {
                    if (self->children != NULL) {
                        GridNode_Walk(self, file, view, &self->center, &self->half, 0, 0, GRID_SIDE, 0, 0, flags);
                    } else if (Culler_TestBox(g_culler, view, &self->center, &self->half, &clip2)) {
                        self->clip = clip2;
                        GridNode_Update(self, file, view, 0, flags);
                    }
                }
            }
            if (size == GRID_SIDE / 2)      /* (nothing reads it after: the original keeps the constant) */
                visible = 0;
        }
    }
    return 0;
}

/* 0x001325c0 (280 B) the texture level for dist (0: the finest): the
   node's quarter of its parent's texture, the drawn size over the
   quarter (k unset without a parent texture, as the original) */
void GridNode_SetLod(GridNode *self, float dist)
{
    Terrain *t;
    s32 *tbl;
    float size, k;
    u8 c;
    s32 u, v;

    if (dist != 0.0f)
        {
        t = self->terrain;
        size = t->scale * (float)(t->fovUnits * (0x10 << self->shift)) / dist;
    }
    else
        {
        size = 10000.0f;
    }
    if (self->parent != NULL && (tbl = self->parent->lod->texIndex) != NULL) {
        c = self->index;
        self->lod->tex = self->terrain->textures[tbl[(((c >> 4) & 0xc) | ((c >> 2) & 3)) * 2]];
        u = self->index & 3;
        v = self->index >> 4;
        self->u0 = 0.25f * (float)u;
        self->v0 = 0.25f * (float)(v & 3);
        self->uvScale = 0.015625f;
        k = 0.25f;
    }
    self->lod->size = size / k;
}

/* 0x001326e0 (44 B) its texture's level range widened to the size */
void GridNode_TouchTexture(GridNode *self)
{
    GridLod *lod = self->lod;

    if (lod->tex != NULL)
        TexImage_LodForSize((PSXTexMap *)lod->tex, lod->size);
}

/* 0x00132710 (676 B) a node in view: a "TR2" leaf queued within the fog;
   otherwise its patch drawn whole when loaded at its level (else the
   children updated when recurse), its vertices refined, and queued
   within the fog */
void GridNode_Update(GridNode *self, s64 file, const void *view, s32 recurse, u32 flags)
{
    GridNode *c;
    s32 i;

    if (self->terrain->format == TERRAIN_FORMAT_TR2) {
        if (self->levels != 0)
            return;
        self->distance = GridNode_ViewDistance(self);
        if (self->distance < g_renderer->vuConstZ) {
            GridNode_SetLod(self, self->distance);
            GridNode_TouchTexture(self);
            GridNode_Queue(self);
        }
    } else {
        self->distance = GridNode_LodDistance(self, flags);
        if (self->patch == NULL || self->field_1c > self->patch->level || self->lod->tex == NULL) {
            if (self->patch != NULL && (self->patch->flags & GP_WHOLE))
                GridPatch_SetWhole(self->patch, 0);
            if (self->childOffset != 0 && recurse) {
                for (i = 0; i < GRID_SIDE * GRID_SIDE; i++) {
                    c = self->children[i];
                    if (c != NULL)
                        GridNode_Update(c, file, view, 1,
                                        flags | ((self->patch != NULL) ? self->patch->flags & GP_WHOLE
                                                                       : 0));
                }
            }
        } else {
            if (!(self->patch->flags & GP_WHOLE))
                GridPatch_SetWhole(self->patch, 1);
        }
        GridNode_Refine(self);
        if (self->distance < g_renderer->vuConstZ) {
            GridNode_SetLod(self, self->distance);
            GridNode_TouchTexture(self);
            GridNode_Queue(self);
        }
    }
}

static inline void GridNode_Refine_In(GridNode *self)
{
    s32 hi;
    GridCellData *cell;
    s32 lo, next, cur, i, end, v;
    GridPatch *p;

    i = 0;
    REFINE_COUNT(self->terrain)++;
    p = self->patch;
    cur = g_gridErrorLevel[p->level];
    next = g_gridErrorLevel[p->nextLevel];
    lo = g_gridErrorLevel[p->loLevel];
    if (lo != 0xff)
        lo++;
    hi = g_gridErrorLevel[p->hiLevel];
    if (hi != 0xff)
        hi++;
    end = self->cell->levelStart[cur];
    end = (end > GRID_VERTS) ? GRID_VERTS : end;
    for (i = self->cell->levelStart[next]; i < end; i++) {
        v = self->cell->order[i];
        if (((self->patch->vflags[v] &= ~GV_WANTED) & (GV_ON | GV_LOCKED | GV_USERS)) == GV_ON) {
            self->patch->vflags[v] &= ~GV_ON;
            BIT_OF(self->patch->flags, 0, 1) = 1;
            GridNode_SetVertex(self, g_gridVertex[v].x, g_gridVertex[v].z, 0);
        }
    }
    if (lo < hi) {
        end = self->cell->levelStart[hi] + 1;
        end = (end > GRID_VERTS) ? GRID_VERTS : end;
        for (i = self->cell->levelStart[lo]; i < end; i++) {
            v = self->cell->order[i];
            if (((self->patch->vflags[v] |= GV_WANTED) & (GV_ON | GV_USERS)) == 0) {
                self->patch->vflags[v] |= GV_ON;
                BIT_OF(self->patch->flags, 0, 1) = 1;
                GridNode_SetVertex(self, g_gridVertex[v].x, g_gridVertex[v].z, GV_ON);
            }
        }
    }
    end = self->cell->levelStart[lo];
    end = (end > GRID_VERTS) ? GRID_VERTS : end;
    for (i = self->cell->levelStart[cur]; i < end; i++) {
        v = self->cell->order[i];
        if (self->patch->vflags[v] & GV_USERS)
            *(s32 *)((u8 *)self->terrain + 0xdc + v * 4) = REFINE_COUNT(self->terrain);
        else
            GridNode_UpdateVertex(self, v);
    }
    self->patch->stamp = PATCH_STAMP(self->terrain);
}

/* 0x001329c0 (792 B) the patch's vertices brought to its levels: the
   ones above the next level dropped, the ones from lo to hi wanted, the
   ones from the current level to lo checked (stamped when used) */
void GridNode_Refine(GridNode *self)
{
    GridNode_Refine_In(self);
}

/* 0x00132ce0 (340 B) vertex v on when it cannot be dropped, else off
   (unless locked) */
void GridNode_UpdateVertex(GridNode *self, s32 v)
{
    s32 x = g_gridVertex[v].x, z = g_gridVertex[v].z;
    u8 *b = &self->patch->vflags[v];

    if (!GridNode_CanDropVertex(self, x, z, v)) {
        if ((*b & (GV_ON | GV_WANTED)) == (GV_ON | GV_WANTED))
            return;
        if ((*b & 0x80)) {
            *b |= GV_WANTED;
            return;
        }
        *b |= GV_ON | GV_WANTED;
        BIT_OF(self->patch->flags, 0, 1) = 1;
        GridNode_SetVertex(self, x, z, GV_ON);
        return;
    }
    if (!(*b & (GV_ON | GV_WANTED)))
        return;
    if (!(*b & GV_ON)) {
        *b &= ~GV_WANTED;
        return;
    }
    if ((*b & 0x10)) {
        *b &= ~GV_WANTED;
        return;
    }
    *b &= ~(GV_ON | GV_WANTED);
    BIT_OF(self->patch->flags, 0, 1) = 1;
    GridNode_SetVertex(self, x, z, 0);
}

/* 0x00132e40 (468 B) vertex (x, z) switched (on 0 or GV_ON): the two
   vertices it depends on referenced or released; the centre one is the
   parent's, at the child's corners */
void GridNode_SetVertex(GridNode *self, s32 x, s32 z, u32 on)
{
    s32 n = x + (z + (z << 4));
    u8 c;

    self->terrain->field_a8[7]++;               /* (+0xc4) */
    if (x == 8 && z == 8) {
        if (self->parent == NULL)
            return;
        c = self->index;
        if ((c & 0x11) == 0x11 || (c & 0x11) == 0) {
            GridNode_RefVertex(self->parent, c & 0xf, (c >> 4) + 1, on, 2, 0);
            c = self->index;
            GridNode_RefVertex(self->parent, (c & 0xf) + 1, c >> 4, on, 4, 0);
        } else {
            GridNode_RefVertex(self->parent, c & 0xf, c >> 4, on, 8, 0);
            c = self->index;
            GridNode_RefVertex(self->parent, (c & 0xf) + 1, (c >> 4) + 1, on, 1, 0);
        }
    } else {
        if (g_gridVertex[n].ax == g_gridVertex[n].bx && g_gridVertex[n].az == g_gridVertex[n].bz)
            return;
        GridNode_RefVertex(self, g_gridVertex[n].ax, g_gridVertex[n].az, on, g_gridVertex[n].abit, 0);
        GridNode_RefVertex(self, g_gridVertex[n].bx, g_gridVertex[n].bz, on, g_gridVertex[n].bbit, 0);
    }
}

/* 0x00133020 (492 B) vertex (x, z) referenced (on) or released by bit:
   switched on with its first user, checked when the last goes; an edge
   vertex passed on to the neighbours unless noProp */
void GridNode_RefVertex(GridNode *self, s32 x, s32 z, u32 on, u32 bit, s32 noProp)
{
    GridCellVert *h;
    s32 changed, prop, v;
    u8 *b;

    if (x < 0 || z < 0 || !(x < 17) || z > 16)
        return;
    changed = 0;
    v = z * 16 + z + x;
    self->terrain->field_a8[6]++;               /* (+0xc0) */
    h = &self->cell->verts[v];
    b = &self->patch->vflags[v];
    prop = 0;
    if (on) {
        if (!(*b & bit)) {
            prop = 1;
            *b |= bit & 0xff;
        }
        if (!((*b & 0x80))) {
            *b |= GV_ON;
            changed = 1;
            prop = 1;
        }
    } else {
        *b &= ~bit & 0xff;
        prop = 1;
        if (!(*b & GV_USERS))
            changed = GridNode_CheckVertex(self, x, z);
    }
    if (changed) {
        BIT_OF(self->patch->flags, 0, 1) = 1;
        GridNode_SetVertex(self, x, z, *b & GV_ON);
    }
    if (prop && self->parent != NULL && !noProp &&
        (x == 0 || x == 16 || z == 0 || z == 16))
        GridNode_PropagateEdge(self->parent, self, x, z, on, bit, h);
}

/* 0x00133210 (444 B) vertex (x, z) with no users: kept or dropped by its
   level (or, refined this frame, by GridNode_CanDropVertex); 1 when it
   switched */
s32 GridNode_CheckVertex(GridNode *self, s32 x, s32 z)
{
    s32 v = x + (z + (z << 4)), changed;
    GridCellVert *h = &self->cell->verts[v];
    u8 *b;
    u8 f;

    changed = 0;
    if (self->level != 0 &&
        (self->patch->stamp == PATCH_STAMP(self->terrain) ||
         self->terrain->field_a8[13 + v] == REFINE_COUNT(self->terrain))) {
        if (GridNode_CanDropVertex(self, x, z, v)) {
            self->patch->vflags[v] &= ~GV_WANTED;
            b = &self->patch->vflags[v];
            if ((*b & GV_ON)) {
                if (!(*b & GV_LOCKED)) {
                    changed = 1;
                    *b &= ~GV_ON;
                }
            }
        } else {
            b = &self->patch->vflags[v];
            if (!(*b & GV_ON))
                changed = 1;
            *b |= GV_ON | GV_WANTED;
        }
    } else {
        b = &self->patch->vflags[v];
        f = *b;
        if (!(f & GV_WANTED)) {
            if (h->level > g_gridErrorLevel[self->patch->loLevel]) {
                *b = f | GV_ON | GV_WANTED;
                changed = 1;
            } else if (!(f & GV_LOCKED)) {
                *b = f & (u8)~GV_ON;
                changed = 1;
            }
        } else if (h->level < g_gridErrorLevel[self->patch->level]) {
            *b = f & (u8)~GV_WANTED;
            b = &self->patch->vflags[v];
            if (!(*b & GV_LOCKED)) {
                changed = 1;
                *b &= ~GV_ON;
            }
        }
    }
    return changed;
}

/* 0x001333d0 (1284 B) vertex (x, z) of the finest grid under self
   referenced or released in every node holding it (but h's own, depth
   levels down at most) */
void GridNode_ShareVertex(GridNode *self, s32 x, s32 z, u32 on, u32 bit, const void *h,
                          s32 depth)
{
    GridNode **ch;
    GridNode *c;
    s32 lv, shift, step, mask, cx, cz, cx1, cz1, lx, i;

    if (self->levels == 0) {
        if (&self->cell->verts[z * 16 + z + x] != h)
            GridNode_RefVertex(self, x, z, on, bit, (s32)h);
    } else {
        shift = 0;
        for (i = 0; i < self->levels; i++)
            shift += 4;
        step = 1 << shift;
        mask = step - 1;
        lx = x & mask;
        if (lx == 0 && (z & mask) == 0 &&
            &self->cell->verts[(z >> shift) * 16 + (z >> shift) + (x >> shift)] != h)
            GridNode_RefVertex(self, x >> shift, z >> shift, on, bit, (s32)h);
        ch = self->children;
        if (ch != NULL && depth < self->levels) {
            cx = x;
            cz = z;
            cx1 = x - 1;
            cz1 = z - 1;
            i = self->levels;
            while (i-- != 0) {
                cx /= 16;
                cz /= 16;
                cx1 /= 16;
                cz1 /= 16;
            }
            if (cx1 == cx) {
                if (cx < 16) {
                    if (cz1 == cz) {
                        if (cz < 16 && (c = ch[cz * 16 + cx]) != NULL)
                            GridNode_ShareVertex(c, lx, z & mask, on, bit, h, depth);
                    } else {
                        if (cz < 16 && (c = ch[cz * 16 + cx]) != NULL)
                            GridNode_ShareVertex(c, lx, z & mask, on, bit, h, depth);
                        if (cz1 < 16 && (c = self->children[cz1 * 16 + cx]) != NULL)
                            GridNode_ShareVertex(c, lx, step + (z & mask), on, bit, h, depth);
                    }
                }
            } else if (cz1 == cz) {
                if (cx < 16 && cz < 16 && (c = ch[cz * 16 + cx]) != NULL)
                    GridNode_ShareVertex(c, lx, z & mask, on, bit, h, depth);
                if (cx1 < 16 && cz < 16 && (c = self->children[cz * 16 + cx1]) != NULL)
                    GridNode_ShareVertex(c, step + lx, z & mask, on, bit, h, depth);
            } else {
                if (cx < 16 && cz < 16 && (c = ch[cz * 16 + cx]) != NULL)
                    GridNode_ShareVertex(c, lx, z & mask, on, bit, h, depth);
                if (cx < 16 && cz1 < 16 && (c = self->children[cz1 * 16 + cx]) != NULL)
                    GridNode_ShareVertex(c, lx, z & (mask + step), on, bit, h, depth);   /* (& for +, as
                                                                                             the original) */
                if (cx1 < 16 && cz < 16 && (c = self->children[cz * 16 + cx1]) != NULL)
                    GridNode_ShareVertex(c, step + lx, z & mask, on, bit, h, depth);
                if (cx1 < 16 && cz1 < 16 && (c = self->children[cz1 * 16 + cx1]) != NULL)
                    GridNode_ShareVertex(c, step + lx, step + (z & mask), on, bit, h, depth);
            }
        }
    }
}

/* 0x001338e0 (1004 B) an edge vertex (x, z) of child passed to the
   children of parent sharing it; a child on parent's border hands it to
   the whole tree from the root */
void GridNode_PropagateEdge(GridNode *parent, GridNode *child, s32 x, s32 z, u32 on, u32 bit,
                            const void *h)
{
    GridNode **ch;
    GridNode *root, *n;
    s32 col, row, i, shift;
    u8 c = child->index;

    col = c & 0xf;
    if (col == 0 || col == 0xf || (c & 0xf0) == 0 || (c & 0xf0) == 0xf0) {
        row = c & 0xf0;
        if (parent == NULL)
            return;
        root = parent;
        while (root->parent != NULL)
            root = root->parent;
        shift = 0;
        for (i = 0; i < parent->levels - 1; i++)
            shift += 4;
        GridNode_ShareVertex(root, (child->cellX + x) << shift, (child->cellZ + z) << shift, on,
                             bit, h, child->levels);
        return;
    }
    i = c;
    if (x == 0) {
        if ((n = (parent->children)[i - 1]) != NULL)
            GridNode_RefVertex(n, 16, z, on, bit, (s32)h);
        if (z == 0) {
            if ((n = parent->children[child->index - 17]) != NULL)
                GridNode_RefVertex(n, 16, 16, on, bit, (s32)h);
            if ((n = parent->children[child->index - 16]) != NULL)
                GridNode_RefVertex(n, 0, 16, on, bit, (s32)h);
        } else if (z == 16) {
            if ((n = parent->children[child->index + 15]) != NULL)
                GridNode_RefVertex(n, 16, 0, on, bit, (s32)h);
            if ((n = parent->children[child->index + 16]) != NULL)
                GridNode_RefVertex(n, 0, 0, on, bit, (s32)h);
        }
    } else if (x == 16) {
        if ((n = (parent->children)[i + 1]) != NULL)
            GridNode_RefVertex(n, 0, z, on, bit, (s32)h);
        if (z == 0) {
            if ((n = parent->children[child->index - 15]) != NULL)
                GridNode_RefVertex(n, 0, 16, on, bit, (s32)h);
            if ((n = parent->children[child->index - 16]) != NULL)
                GridNode_RefVertex(n, 16, 16, on, bit, (s32)h);
        } else if (z == 16) {
            if ((n = parent->children[child->index + 17]) != NULL)
                GridNode_RefVertex(n, 0, 0, on, bit, (s32)h);
            if ((n = parent->children[child->index + 16]) != NULL)
                GridNode_RefVertex(n, 16, 0, on, bit, (s32)h);
        }
    } else if (z == 0) {
        if ((n = (parent->children)[i - 16]) != NULL)
            GridNode_RefVertex(n, x, 16, on, bit, (s32)h);
    } else if (z == 16) {
        if ((n = (parent->children)[i + 16]) != NULL)
            GridNode_RefVertex(n, x, 0, on, bit, (s32)h);
    }
}

/* 0x00133cd0 (68 B) a dtor with nothing to destroy (not referenced) */
GridNode *GridNode_DeleteOnly(GridNode *self, short flag)
{
    if (self != NULL && flag > 0)
        Mem_Delete(self);
    return self;
}

/* ============================== Part 2: the dtor and the queries */

#define GRIDNODE_VTABLE         (GridNode_vtable)
#define GRIDNODE_SLOT_DTOR      0x08    /* 0 (short flag) */
#define CELL_CALL(c, slot, T)   VIRTUAL_CALL_AT(4, (slot), T)
#define NORMAL_SCALE            0.007874016f    /* 1 / 127 */

/* 0x00133d20 (216 B) vtable slot 0: the children deleted */
GridNode *GridNode_dtor(GridNode *self, short flag)
{
    GridNode *c;
    s32 i;

    if (self != NULL) {
        self->vptr = GRIDNODE_VTABLE;
        if (self->childOffsets != NULL)
            Mem_FreeUntagged(self->childOffsets);
        if (self->children != NULL) {
            for (i = 0; i < GRID_SIDE * GRID_SIDE; i++) {
                c = self->children[i];
                if (c != NULL && c != NULL)
                    VIRTUAL_CALL(c, vptr, GRIDNODE_SLOT_DTOR, GridNode *(*)(GridNode *, short))(c, 1);
            }
            Mem_FreeUntagged(self->children);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* the cell's height at (x, z), blended over its base and scaled
   (inlined) */
static inline float GridNode_Height(GridNode *self, s32 x, s32 z)
{
    GridCellData *cell = self->cell;
    s32 base, h;

    if (self->blend == 1.0f)
        return self->heightScale *
               (float)CELL_CALL(cell, CELL_SLOT_HEIGHT, s32 (*)(GridCellData *, s32, s32))(
                   cell, x, z);
    base = cell->base;
    h = CELL_CALL(cell, CELL_SLOT_HEIGHT, s32 (*)(GridCellData *, s32, s32))(cell, x, z);
    return self->heightScale * ((float)base + self->blend * (float)(h - base));
}

/* a * b (inlined) */
static inline float GridNode_Scale(float a, float b)
{
    return a * b;
}

/* the cell's normal at (x, z) into n (x and z by the blend) (inlined) */
static inline void GridNode_Normal(GridNode *self, s32 x, s32 z, float *n, float k, float ky)
{
    const s8 *c = CELL_CALL(self->cell, CELL_SLOT_NORMAL,
                            const s8 *(*)(GridCellData *, s32, s32))(self->cell, x, z);

    n[0] = (float)c[0] * k;
    n[1] = (float)c[1] * ky;
    n[2] = (float)c[2] * k;
}

/* the cell's raw height at (x, z) (inlined) */
static inline s32 GridNode_RawHeight(GridNode *self, s32 x, s32 z)
{
    GridCellData *cell = self->cell;

    return CELL_CALL(cell, CELL_SLOT_HEIGHT, s32 (*)(GridCellData *, s32, s32))(cell, x, z);
}

/* the cell's height at (x, z) blended over its base, unscaled (inlined) */
static inline float GridNode_BlendedHeight(GridNode *self, s32 x, s32 z)
{
    GridCellData *cell = self->cell;
    s32 base, h;

    base = cell->base;
    h = CELL_CALL(cell, CELL_SLOT_HEIGHT, s32 (*)(GridCellData *, s32, s32))(cell, x, z);
    return (float)base + self->blend * (float)(h - base);
}

/* 0x00133e00 (1384 B) the leaf under (x, z) (finest units) found; the
   heights of its cell's corners (x, z), (x + step, z), (x, z + step),
   (x + step, z + step) into heights[0, 1, 2, 3] - normals (Vec4s) and
   material bytes in the same order when given. 0 without a leaf. */
int GridNode_GetCorners(GridNode *self, s32 x, s32 z, float *heights, float *normals,
                        u8 *materials, s32 step)
{
    GridNode *node = self;
    s32 i;
    s32 lv = node->levels;
    s32 shift = lv << 2, cx, mask, cz;
    float k, hs;

    for (i = 0; i < lv; i++) {
        if (node->children != NULL) {
            mask = ~(-1 << shift);
            cx = x >> shift;
            cz = z >> shift;
            if (!(cx < 16) || !(cz < 16) || (node = node->children[cx + cz * 16]) == NULL)
                return 0;
            x &= mask;
            z &= mask;
            shift -= 4;
        } else
            return 0;
    }
    if (node != NULL) {
        hs = node->heightScale;
        if (node->blend == 1.0f) {
            heights[0] = hs * (float)GridNode_RawHeight(node, x, z);
            heights[1] = hs * (float)GridNode_RawHeight(node, x + step, z);
            heights[3] = hs * (float)GridNode_RawHeight(node, x + step, z + step);
            heights[2] = hs * (float)GridNode_RawHeight(node, x, z + step);
        } else {
            heights[0] = hs * GridNode_BlendedHeight(node, x, z);
            heights[1] = hs * GridNode_BlendedHeight(node, x + step, z);
            heights[3] = hs * GridNode_BlendedHeight(node, x + step, z + step);
            heights[2] = hs * GridNode_BlendedHeight(node, x, z + step);
        }
        if (normals != NULL) {
            k = GridNode_Scale(node->blend, NORMAL_SCALE);
            GridNode_Normal(node, x, z, &normals[0], k, NORMAL_SCALE);
            GridNode_Normal(node, x + step, z, &normals[4], k, NORMAL_SCALE);
            GridNode_Normal(node, x + step, z + step, &normals[0xc], k, NORMAL_SCALE);
            GridNode_Normal(node, x, z + step, &normals[8], k, NORMAL_SCALE);
        }
        if (materials != NULL) {
            materials[0] = CELL_CALL(node->cell, CELL_SLOT_MATERIAL,
                                     u8 (*)(GridCellData *, s32, s32))(node->cell, x, z);
            materials[1] = CELL_CALL(node->cell, CELL_SLOT_MATERIAL,
                                     u8 (*)(GridCellData *, s32, s32))(node->cell, x + step, z);
            materials[3] = CELL_CALL(node->cell, CELL_SLOT_MATERIAL,
                                     u8 (*)(GridCellData *, s32, s32))(node->cell, x + step,
                                                                       z + step);
            materials[2] = CELL_CALL(node->cell, CELL_SLOT_MATERIAL,
                                     u8 (*)(GridCellData *, s32, s32))(node->cell, x, z + step);
        }
    } else
        return 0;
    return 1;
}

/* a Vec4 local's default: (0, 0, 0, 1) from vf0 (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

/* the crossings of the segment lo..hi with the grid lines across axis
   0 (x) or 1 (y), cell apart, into p: lo itself when it lies on one;
   their count (inlined twice) */
static inline s32 GridNode_Crossings(const Vec4 *lo, const Vec4 *hi, s32 axis, float cell, Vec4 *p,
                                     float dz, float d, float e)
{
    const float *l = &lo->x, *h = &hi->x;
    float step, k, kz, c, o, z, dk, dkz;
    s32 n = 0;

    if (d != 0.0f) {
        step = (d < 0.0f) ? -cell : cell;
        kz = dz / d;
        c = step * (float)(s32)(l[axis] / step);
        k = e / d;
        z = lo->z;
        o = l[1 - axis];
        if (step < 0.0f)
            c = c - step;
        dk = step * k;
        dkz = step * kz;
        if (c == l[axis]) {
            p[n].x = lo->x;
            p[n].y = lo->y;
            p[n].z = lo->z;
            n++;
        } else {
            c = c + step;
            if ((d > 0.0f && c <= h[axis]) || (d < 0.0f && c >= h[axis])) {
                (&p[n].x)[axis] = c;
                o = o + k * (c - l[axis]);
                (&p[n].x)[1 - axis] = o;
                z = z + kz * (c - l[axis]);
                p[n].z = z;
                n++;
            }
        }
        if (d > 0.0f) {
            while ((c = c + step) <= h[axis]) {
                o = o + dk;
                (&p[n].x)[axis] = c;
                z = z + dkz;
                (&p[n].x)[1 - axis] = o;
                p[n].z = z;
                n++;
            }
        } else if (d < 0.0f) {
            while ((c = c + step) >= h[axis]) {
                o = o + dk;
                (&p[n].x)[axis] = c;
                z = z + dkz;
                (&p[n].x)[1 - axis] = o;
                p[n].z = z;
                n++;
            }
        }
    }
    return n;
}

/* the segment lo..hi cut at the grid lines cell apart: the x and the y
   crossings merged by distance (shared points once), lo first unless
   on a line, hi last; the points' count (inlined into both queries) */
/* a point's x, y and z */
#define VEC3_COPY(d, s) ((d).x = (s).x, (d).y = (s).y, (d).z = (s).z)

#define GridNode_CutSegment(lo, hi, cell, xs, ys, pts, n, i, ix, iy) \
{ \
    float dx, dy, dz; \
    s32 nx, ny; \
 \
    dx = hi->x - lo->x; \
    dy = hi->y - lo->y; \
    dz = hi->z - lo->z; \
    nx = GridNode_Crossings(lo, hi, 0, cell, xs, dz, dx, dy); \
    ny = GridNode_Crossings(lo, hi, 1, cell, ys, dz, dy, dx); \
    n = nx + ny; \
    ix = 0; \
    iy = 0; \
    i = 0; \
    if ((xs[0].x != lo->x || xs[0].y != lo->y) && (ys[0].x != lo->x || ys[0].y != lo->y)) { \
        pts[i].x = lo->x; \
        pts[i].y = lo->y; \
        pts[i].z = lo->z; \
        i++; \
        n++; \
    } \
    if (dx == 0.0f) { \
        for (; i < n; i++) { \
            VEC3_COPY(pts[i], ys[iy]); \
            iy++; \
        } \
    } else { \
        for (; i < n; i++) { \
            if (ix < nx) { \
                if (iy < ny) { \
                    if ((dx > 0.0f && xs[ix].x < ys[iy].x) || (dx < 0.0f && xs[ix].x > ys[iy].x)) { \
                        VEC3_COPY(pts[i], xs[ix]); \
                        ix++; \
                        if (pts[i].x == ys[iy].x || pts[i].y == ys[iy].y) { \
                            iy++; \
                            n--; \
                        } \
                    } else { \
                        VEC3_COPY(pts[i], ys[iy]); \
                        iy++; \
                        if (pts[i].x == xs[ix].x || pts[i].y == xs[ix].y) { \
                            ix++; \
                            n--; \
                        } \
                    } \
                } else { \
                    if (i == 0 || pts[i - 1].x != xs[ix].x || pts[i - 1].y != xs[ix].y) \
                        VEC3_COPY(pts[i], xs[ix]); \
                    else \
                        n--; \
                    ix++; \
                } \
            } else { \
                if (i == 0 || pts[i - 1].x != ys[iy].x || pts[i - 1].y != ys[iy].y) \
                    VEC3_COPY(pts[i], ys[iy]); \
                else \
                    n--; \
                iy++; \
            } \
        } \
    } \
    if (hi->x != pts[n - 1].x || hi->y != pts[n - 1].y) { \
        pts[n].x = hi->x; \
        pts[n].y = hi->y; \
        pts[n].z = hi->z; \
        n++; \
    } \
}

#define GRIDNODE_CROSSINGS_X(cnt, lo, hi, axis, cell, p, dz, d, e) \
{ \
    const float *l = &(lo)->x, *h = &(hi)->x; \
    float step, kz, k, z, o, c, dk, dkz; \
 \
    if ((d) != 0.0f) { \
        step = ((d) < 0.0f) ? -(cell) : (cell); \
        kz = (dz) / (d); \
        c = step * (float)(s32)(l[(axis)] / step); \
        k = (e) / (d); \
        z = (lo)->z; \
        o = l[1 - (axis)]; \
        if (step < 0.0f) \
            c = c - step; \
        dk = step * k; \
        dkz = step * kz; \
        if (c == l[(axis)]) { \
            (p)[(cnt)].x = (lo)->x; \
            (p)[(cnt)].y = (lo)->y; \
            (p)[(cnt)].z = (lo)->z; \
            (cnt)++; \
        } else { \
            c = c + step; \
            if (((d) > 0.0f && c <= h[(axis)]) || ((d) < 0.0f && c >= h[(axis)])) { \
                (&(p)[(cnt)].x)[(axis)] = c; \
                o = o + k * (c - l[(axis)]); \
                (&(p)[(cnt)].x)[1 - (axis)] = o; \
                z = z + kz * (c - l[(axis)]); \
                (p)[(cnt)].z = z; \
                (cnt)++; \
            } \
        } \
        if ((d) > 0.0f) { \
            while ((c = c + step) <= h[(axis)]) { \
                o = o + dk; \
                (&(p)[(cnt)].x)[(axis)] = c; \
                z = z + dkz; \
                (&(p)[(cnt)].x)[1 - (axis)] = o; \
                (p)[(cnt)].z = z; \
                (cnt)++; \
            } \
        } else if ((d) < 0.0f) { \
            while ((c = c + step) >= h[(axis)]) { \
                o = o + dk; \
                (&(p)[(cnt)].x)[(axis)] = c; \
                z = z + dkz; \
                (&(p)[(cnt)].x)[1 - (axis)] = o; \
                (p)[(cnt)].z = z; \
                (cnt)++; \
            } \
        } \
    } \
}

/* the same for y: x (interpolated) is stored before y */
#define GRIDNODE_CROSSINGS_Y(cnt, lo, hi, axis, cell, p, dz, d, e) \
{ \
    const float *l = &(lo)->x, *h = &(hi)->x; \
    float step, kz, k, z, o, c, dk, dkz; \
 \
    if ((d) != 0.0f) { \
        step = ((d) < 0.0f) ? -(cell) : (cell); \
        kz = (dz) / (d); \
        c = step * (float)(s32)(l[(axis)] / step); \
        k = (e) / (d); \
        z = (lo)->z; \
        o = l[1 - (axis)]; \
        if (step < 0.0f) \
            c = c - step; \
        dk = step * k; \
        dkz = step * kz; \
        if (c == l[(axis)]) { \
            (p)[(cnt)].x = (lo)->x; \
            (p)[(cnt)].y = (lo)->y; \
            (p)[(cnt)].z = (lo)->z; \
            (cnt)++; \
        } else { \
            c = c + step; \
            if (((d) > 0.0f && c <= h[(axis)]) || ((d) < 0.0f && c >= h[(axis)])) { \
                o = o + k * (c - l[(axis)]); \
                (&(p)[(cnt)].x)[1 - (axis)] = o; \
                (&(p)[(cnt)].x)[(axis)] = c; \
                z = z + kz * (c - l[(axis)]); \
                (p)[(cnt)].z = z; \
                (cnt)++; \
            } \
        } \
        if ((d) > 0.0f) { \
            while ((c = c + step) <= h[(axis)]) { \
                o = o + dk; \
                z = z + dkz; \
                (&(p)[(cnt)].x)[1 - (axis)] = o; \
                (&(p)[(cnt)].x)[(axis)] = c; \
                (p)[(cnt)].z = z; \
                (cnt)++; \
            } \
        } else if ((d) < 0.0f) { \
            while ((c = c + step) >= h[(axis)]) { \
                o = o + dk; \
                z = z + dkz; \
                (&(p)[(cnt)].x)[1 - (axis)] = o; \
                (&(p)[(cnt)].x)[(axis)] = c; \
                (p)[(cnt)].z = z; \
                (cnt)++; \
            } \
        } \
    } \
}

#define GridNode_CutSegmentW(lo, hi, cell, shift, xs, ys, pts, n, i, ix, iy) \
{ \
    float dx, dy, dz; \
    s32 nx, ny; \
 \
    dx = hi->x - lo->x; \
    dy = hi->y - lo->y; \
    dz = hi->z - lo->z; \
    cell = (float)(1 << (shift)); \
    ix = 0; \
    iy = 0; \
    GRIDNODE_CROSSINGS_X(ix, lo, hi, 0, cell, xs, dz, dx, dy) \
    GRIDNODE_CROSSINGS_Y(iy, lo, hi, 1, cell, ys, dz, dy, dx) \
    nx = ix; \
    ny = iy; \
    n = nx + ny; \
    ix = 0; \
    iy = 0; \
    i = 0; \
    if ((xs[0].x != lo->x || xs[0].y != lo->y) && (ys[0].x != lo->x || ys[0].y != lo->y)) { \
        pts[i].x = lo->x; \
        pts[i].y = lo->y; \
        pts[i].z = lo->z; \
        i++; \
        n++; \
    } \
    if (dx == 0.0f) { \
        for (; i < n; i++) { \
            VEC3_COPY(pts[i], ys[iy]); \
            iy++; \
        } \
    } else { \
        for (; i < n; i++) { \
            if (ix < nx) { \
                if (iy < ny) { \
                    if ((dx > 0.0f && xs[ix].x < ys[iy].x) || (dx < 0.0f && xs[ix].x > ys[iy].x)) { \
                        VEC3_COPY(pts[i], xs[ix]); \
                        ix++; \
                        if (pts[i].x == ys[iy].x || pts[i].y == ys[iy].y) { \
                            iy++; \
                            n--; \
                        } \
                    } else { \
                        VEC3_COPY(pts[i], ys[iy]); \
                        iy++; \
                        if (pts[i].x == xs[ix].x || pts[i].y == xs[ix].y) { \
                            ix++; \
                            n--; \
                        } \
                    } \
                } else { \
                    if (i == 0 || pts[i - 1].x != xs[ix].x || pts[i - 1].y != xs[ix].y) \
                        VEC3_COPY(pts[i], xs[ix]); \
                    else \
                        n--; \
                    ix++; \
                } \
            } else { \
                if (i == 0 || pts[i - 1].x != ys[iy].x || pts[i - 1].y != ys[iy].y) \
                    VEC3_COPY(pts[i], ys[iy]); \
                else \
                    n--; \
                iy++; \
            } \
        } \
    } \
    if (hi->x != pts[n - 1].x || hi->y != pts[n - 1].y) { \
        pts[n].x = hi->x; \
        pts[n].y = hi->y; \
        pts[n].z = hi->z; \
        n++; \
    } \
}

/* the blended, scaled height of cell vertex v (inlined) */
static inline float GridNode_HeightAt(GridNode *self, s32 v)
{
    s32 h = CELL_CALL(self->cell, CELL_SLOT_HEIGHT_AT, s32 (*)(GridCellData *, s32))(self->cell,
                                                                                        v);

    return self->heightScale * ((float)self->cell->base + self->blend * (float)(h - self->cell->base));
}

/* p (on a triangle's plane) within the unit cell x0..x1, y0..y1 and on the
   triangle's side: at least as near to the triangle's own corner as to the
   one across. GRID_IN_TRI: the own corner is (ax, ay); GRID_IN_TRI2 (the
   cell's second triangle, same corners given): (bx, by) */
#define GRID_IN_CELL (p.x <= x1 && p.x >= x0 && p.y <= y1 && p.y >= y0)
#define GRID_TO_CORNERS(ax, ay, bx, by) \
    ex = p.x - (ax), ey = p.y - (ay), gx = p.x - (bx), gy = p.y - (by)
#define GRID_IN_TRI(ax, ay, bx, by) \
    (GRID_IN_CELL && (GRID_TO_CORNERS(ax, ay, bx, by), ex * ex + ey * ey <= gx * gx + gy * gy))
#define GRID_IN_TRI2(ax, ay, bx, by) \
    (GRID_IN_CELL && (GRID_TO_CORNERS(ax, ay, bx, by), gx * gx + gy * gy <= ex * ex + ey * ey))

/* 0x00134370 (5044 B) vtable slot 1: where the segment lo..hi (node
   terms, z up) first meets the ground: cut at the grid lines as Collect
   does, each piece tried in the child under its middle; in a leaf, each
   piece's unit cell (two triangles split by parity) whose heights it
   meets. hit gets the point (the root's x and y), leaf, cx and cz (the
   vertex nearest, leaf terms) when given; a point off the segment's box
   ends the search (0, as the original) */
int GridNode_Intersect(GridNode *self, const Vec4 *lo, const Vec4 *hi, Vec4 *hit,
                       GridNode **leaf, s32 *cx, s32 *cz)
{
    Vec4 xs[17], ys[17], pts[34], p, a, b, c, d, e;
    GridNode *n;
    float cell, fx, fz, ex, ey, gx, gy, ox, oy, h0, h1, h2, h3, zmin, zmax, x0, y0, x1, y1;
    s32 ix, iz, cnt, k, v, ci;

    VU0_SET_DEFAULT_ARRAY(&xs[0], &xs[17]);
    VU0_SET_DEFAULT_ARRAY(&ys[0], &ys[17]);
    VU0_SET_DEFAULT_ARRAY(&pts[0], &pts[34]);
    Vec4_Default(&p);
    Vec4_Default(&a);
    Vec4_Default(&b);
    Vec4_Default(&c);
    GridNode_CutSegmentW(lo, hi, cell, self->shift, xs, ys, pts, cnt, k, ix, iz);
    if (self->children != NULL) {
        for (k = 0; k < cnt - 1; k++) {
            fx = (pts[k].x + pts[k + 1].x) / (cell * 2.0f);
            fz = (pts[k].y + pts[k + 1].y) / (cell * 2.0f);
            ix = (s32)fx;
            iz = (s32)fz;
            if (ix == 16)
                ix = 15;
            if (iz == 16)
                iz = 15;
            ci = ix + iz * 16;
            {
                GridNode *cnt = self->children[ci];
                if (cnt == NULL)
                    continue;
                if (pts[k].z < cnt->minZ && pts[k + 1].z < cnt->minZ)
                    continue;
                if (!(pts[k].z <= cnt->maxZ || pts[k + 1].z <= cnt->maxZ))
                    continue;
                ox = (float)ix * cell;
            }
            oy = (float)iz * cell;
            (V4 &)d = (V4 &)pts[k] - V4(ox, oy, 0.0f, 1.0f);
            (V4 &)e = (V4 &)pts[k + 1] - V4(ox, oy, 0.0f, 1.0f);
            {
                GridNode *cnt = self->children[ci];
                if (VIRTUAL_CALL(cnt, vptr, GRIDNODE_SLOT_INTERSECT, int (*)(GridNode *, Vec4 *, Vec4 *, Vec4 *, GridNode **, s32 *, s32 *))(cnt, &d, &e, hit, leaf, cx, cz))
                    return 1;
            }
        }
    } else {
        for (k = 0; k < cnt - 1; k++) {
            fx = (pts[k].x + pts[k + 1].x) / (cell * 2.0f);
            fz = (pts[k].y + pts[k + 1].y) / (cell * 2.0f);
            ix = (s32)fx;
            iz = (s32)fz;
            v = ix + (iz + iz * 16);
            h0 = GridNode_HeightAt(self, v);
            h1 = GridNode_HeightAt(self, v + 1);
            h2 = GridNode_HeightAt(self, v + 17);
            h3 = GridNode_HeightAt(self, v + 18);
            zmin = FMIN(FMIN(h0, h1), FMIN(h2, h3));
            zmax = FMAX(FMAX(h0, h1), FMAX(h2, h3));
            if (pts[k].z < zmin && pts[k + 1].z < zmin)
                continue;
            if (!(pts[k].z <= zmax || pts[k + 1].z <= zmax))
                continue;
            x0 = (float)ix;
            y0 = (float)iz;
            x1 = x0 + 1.0f;
            y1 = y0 + 1.0f;
            if ((ix & 1) != (iz & 1)) {
                (V4 &)a = V4(x0, y0, h0, 1.0f);
                (V4 &)b = V4(x1, y0, h1, 1.0f);
                (V4 &)c = V4(x0, y1, h2, 1.0f);
                Math_LineTrianglePlane(&pts[k], &pts[k + 1], &a, &b, &c, &p);
                if (GRID_IN_TRI(x0, y0, x1, y1))
                    goto found;
                (V4 &)a = V4(x1, y0, h1, 1.0f);
                (V4 &)b = V4(x1, y1, h3, 1.0f);
                (V4 &)c = V4(x0, y1, h2, 1.0f);
                Math_LineTrianglePlane(&pts[k], &pts[k + 1], &a, &b, &c, &p);
                if (GRID_IN_TRI2(x0, y0, x1, y1))
                    goto found;
            } else {
                (V4 &)a = V4(x0, y0, h0, 1.0f);
                (V4 &)b = V4(x1, y0, h1, 1.0f);
                (V4 &)c = V4(x1, y1, h3, 1.0f);
                Math_LineTrianglePlane(&pts[k], &pts[k + 1], &a, &b, &c, &p);
                if (GRID_IN_TRI(x1, y0, x0, y1))
                    goto found;
                (V4 &)a = V4(x0, y0, h0, 1.0f);
                (V4 &)b = V4(x1, y1, h3, 1.0f);
                (V4 &)c = V4(x0, y1, h2, 1.0f);
                Math_LineTrianglePlane(&pts[k], &pts[k + 1], &a, &b, &c, &p);
                if (GRID_IN_TRI2(x1, y0, x0, y1))
                    goto found;
            }
        }
    }
    return 0;
found:
    if ((p.x < lo->x && p.x < hi->x) || !(p.x <= lo->x || p.x <= hi->x) ||
        (p.y < lo->y && p.y < hi->y) || !(p.y <= lo->y || p.y <= hi->y) ||
        (p.z < lo->z && p.z < hi->z) || !(p.z <= lo->z || p.z <= hi->z))
        return 0;
    hit->x = p.x + (float)(s32)((u32)self->cellX << (self->levels << 2));
    hit->y = p.y + (float)(s32)((u32)self->cellZ << (self->levels << 2));
    hit->z = p.z;
    if (leaf != NULL)
        *leaf = self;
    if (cx != NULL)
        *cx = (s32)(0.5f + p.x);
    if (cz != NULL)
        *cz = (s32)(0.5f + p.y);
    return 1;
}

/* 0x00135730 (2928 B) vtable slot 2: the leaves the segment lo..hi
   (node terms, z up) passes over, into out (at most max, *count kept):
   the segment cut at the grid lines (the x and y crossings merged by
   distance), each piece handed to the child under its middle when the
   piece's heights meet the child's; 1 as soon as out is full, else
   count != NULL (the merge's control flow as the readable dump gives it) */
int GridNode_Collect(GridNode *self, const Vec4 *lo, const Vec4 *hi, GridNode **out,
                     s32 *count, s32 max)
{
    V4 xs[17], ys[17], pts[34];
    V4 unused0, unused1, unused2, unused3;      /* (constructed, never used) */
    GridNode *c;
    float cell, fx, fz;
    s32 cx, cz, n, k, ci;

    if (self->children != NULL) {
        GridNode_CutSegmentW(lo, hi, cell, self->shift, xs, ys, pts, n, k, cx, cz);
        for (k = 0; k < n - 1; k++) {
            fx = (pts[k].x + pts[k + 1].x) / (cell * 2.0f);
            fz = (pts[k].y + pts[k + 1].y) / (cell * 2.0f);
            cx = (s32)fx;
            cz = (s32)fz;
            if (cx == 16)
                cx = 15;
            if (cz == 16)
                cz = 15;
            ci = cx + cz * 16;
            c = self->children[ci];
            if (c == NULL)
                continue;
            if (!(pts[k].z >= c->minZ || pts[k + 1].z >= c->minZ))
                continue;
            if (!(pts[k].z <= c->maxZ || pts[k + 1].z <= c->maxZ))
                continue;
            {
                V4 a = pts[k] - V4((float)cx * cell, (float)cz * cell, 0.0f, 1.0f);
                V4 b = pts[k + 1] - V4((float)cx * cell, (float)cz * cell, 0.0f, 1.0f);

                {
                    GridNode *child = self->children[ci];
                    if (VIRTUAL_CALL(child, vptr, GRIDNODE_SLOT_COLLECT, int (*)(GridNode *, Vec4 *, Vec4 *, GridNode **, s32 *, s32))(child, &a, &b, out, count, max) &&
                        *count == max)
                        return 1;
                }
            }
        }
    } else {
        if (*count < max)
            out[(*count)++] = self;
        return 1;
    }
    return (count == NULL) ? 0 : 1;
}

/* 0x001362a0 (132 B) the leaf at cell (x, z) (finest units), or NULL */
GridNode *GridNode_Find(GridNode *self, s32 x, s32 z)
{
    GridNode *c;

    if (self->children != NULL) {
        c = self->children[((z >> self->shift) & 0xf) * 16 + ((x >> self->shift) & 0xf)];
        if (!(c != NULL))
            return NULL;
        return GridNode_Find(c, x, z);
    }
    if (self->cellX == x && self->cellZ == z)
        return self;
    return NULL;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *GridNode_typeinfo[2] = { "GridNode", 0 };            /* 0x0041e798 */
void *GridNode_vtable[] = {                   /* 0x004522b0 */
    (void *)GridNode_typeinfo, 0, (void *)GridNode_dtor, (void *)GridNode_Intersect, (void *)GridNode_Collect,
};

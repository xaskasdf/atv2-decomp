/* SearchNode.cpp - curated reconstruction of TU "SearchNode.cpp"
 * (0x1a2630-0x1a384f, asserts at 0x421ff0): SearchNode (vtable 0x4540c0 :
 * GameObject, 0xb0 B; see curated/search_node.h), the zones of the portal
 * visibility. SearchMethod.cpp ends before it.
 *
 * Update (on the camera's node) stamps a new view, opens the node to the
 * whole screen and pushes the rectangles through the portals seen
 * (Extend, recursively: a node seen again from a wider opening is pushed
 * again); then Cull walks the nodes seen once, giving each the
 * view-projection of its rectangle and running its search methods.
 * Render draws the nodes seen, the farthest first, each behind its own
 * GS scissor.
 *
 * Checked against the disassembly.
 */
#include "curated/search_node.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/debug_console.h"      /* DebugConsole_* */
#include "curated/matrix.h"           /* Mat_Frustum */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498550 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498560 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498570 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498580 (not used) */

extern float PolyTan(float x);                                                  /* FUN_001ab2a0 */

static const char kFile[] = "SearchNode.cpp";

/* the stamps of a view (seen) and of a pass over the nodes (culled,
   drawn) */
u16  g_viewStamp = 0;                           /* 0x00461260 (gp-0x7c90) */
u16  g_drawStamp = 0;                           /* 0x00461264 (gp-0x7c8c) */

s32  g_searchNodeUpdated = 0;                   /* 0x00498590 */
SearchNode *g_outsideNode = NULL;               /* 0x00498598 */
s32  g_drawPortals = 0;                         /* 0x004985a0 */
s32  g_drawDepth = 0;                           /* 0x004985a8 */
static s32 s_renderDepth = 0;                   /* 0x004985b0 Render's recursion */
static s32 s_debugChannel = -1;                 /* 0x00404ff8 */

#define SM_CALL(m, slot)        VIRTUAL_CALL((m), vptr, (slot), void (*)(SearchMethod *))(m)

static s32 SearchNode_Extend(SearchNode *self, const Vec2 *quad);
static s32 SearchNode_Cull(SearchNode *self);
static ScissorPacket *SearchNode_BuildScissor(SearchNode *self, ScissorPacket *pkt);
static void SearchNode_BuildProjection(SearchNode *self);

/* 0x001a2630 (84 B) */
SearchNode *SearchNode_ctor(SearchNode *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = SearchNode_vtable;
    self->portals = NULL;
    self->method1 = NULL;
    self->method2 = NULL;
    self->id = 0;
    self->hidden = NULL;
    self->hiddenCount = 0;
    self->showOutside = 0;
    self->scissor = NULL;
    return self;
}

/* 0x001a2690 (252 B) vtable slot 0 */
SearchNode *SearchNode_dtor(SearchNode *self, short flag)
{
    SearchPortal *p, *next;

    if (self != NULL) {
        self->base.vptr = SearchNode_vtable;
        for (p = self->portals; p != NULL; p = next) {
            next = p->next;
            Mem_Free(p, kFile, 46);
        }
        if (self->hidden != NULL)
            Mem_FreeUntagged(self->hidden);
        if (self->method1 != NULL)
            VIRTUAL_CALL(self->method1, vptr, 0x10, s32 (*)(SearchMethod *))(self->method1);  /* Release */
        if (self->method2 != NULL)
            VIRTUAL_CALL(self->method2, vptr, 0x10, s32 (*)(SearchMethod *))(self->method2);
        if (self->scissor != NULL)
            Mem_Free(self->scissor, kFile, 53);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001a2790 (8 B) vtable slot 23: the base's (a tail call) */
int SearchNode_KeyDown(SearchNode *self, s32 a, s32 b)
{
    return GameObject_KeyDown(&self->base, a, b);
}

/* 0x001a27a0 (112 B) a portal to target, in front of the others */
void SearchNode_AddPortal(SearchNode *self, SearchNode *target, Portal *portal)
{
    SearchPortal *p = (SearchPortal *)Mem_AllocTemp(sizeof(SearchPortal), kFile, 92);

    p->next = self->portals;
    p->target = target;
    p->portal = portal;
    p->nearDist = 0.0f;
    p->farDist = 3.4028235e38f;
    self->portals = p;
}

/* 0x001a2810 (104 B) the first search method (the old one released, the
   new one referenced) */
s32 SearchNode_SetMethod1(SearchNode *self, SearchMethod *m)
{
    if (self->method1 != NULL)
        VIRTUAL_CALL(self->method1, vptr, 0x10, s32 (*)(SearchMethod *))(self->method1);  /* Release */
    m->field_10 = 1;
    self->method1 = m;
    VIRTUAL_CALL(self->method1, vptr, 0xc, void (*)(SearchMethod *))(self->method1);      /* AddRef */
    return 0;
}

/* 0x001a2880 (104 B) the second */
s32 SearchNode_SetMethod2(SearchNode *self, SearchMethod *m)
{
    if (self->method2 != NULL)
        VIRTUAL_CALL(self->method2, vptr, 0x10, s32 (*)(SearchMethod *))(self->method2);  /* Release */
    m->field_10 = 2;
    self->method2 = m;
    VIRTUAL_CALL(self->method2, vptr, 0xc, void (*)(SearchMethod *))(self->method2);      /* AddRef */
    return 0;
}

/* 0x001a28f0 (328 B) the ids of the nodes not to be seen through this one
   (copied) */
void SearchNode_SetHidden(SearchNode *self, const s32 *ids, s32 count)
{
    s32 i;

    if (self->hidden != NULL)
        Mem_FreeUntagged(self->hidden);
    self->hiddenCount = count;
    self->hidden = (s32 *)Mem_Alloc(count * 4, kFile, 131);
    for (i = 0; i < count; i++)
        self->hidden[i] = ids[i];
}

/* 0x001a2a40 (48 B) the method of slot mask (1 or 2) */
SearchMethod *SearchNode_GetMethod(SearchNode *self, u32 mask)
{
    if (mask & 1)
        return self->method1;
    if (mask & 2)
        return self->method2;
    return NULL;
}

/* 0x001a2a70 (8 B) vtable slot 14 (PrepareGeom): nothing */
s32 SearchNode_PrepareGeom(SearchNode *self)
{
    (void)self;
    return 0;
}

/* 0x001a2a80 (520 B): a new view from this node (the camera's): open to
   the whole screen, the nodes seen through its portals extended (not those
   filter hides); then the passes: this node's projection and searches, and
   the nodes seen (Cull), and the outside when it is seen from here */
s32 SearchNode_Update(SearchNode *self, SearchNode *filter)
{
    SearchPortal *p = self->portals;
    Vec2 quad[8], clipped[8];                               /* (empty Vec2 ctors) */
    Vec2 *v;

    v = quad;
    do {
        Vec2_ctor(v);
        v++;
    } while (v < quad + 4);
    v = clipped;
    do {
        Vec2_ctor(v);
        v++;
    } while (v < clipped + 4);
    g_viewStamp++;
    self->viewStamp = g_viewStamp;
    self->minX = -1.0f;
    self->maxX = 1.0f;
    self->minY = -1.0f;
    self->maxY = 1.0f;
    g_searchNodeUpdated = 0;
    for (; p != NULL; p = p->next) {
        if (Portal_Project(p->portal, quad, g_renderer->camera) &&
            Quad_Clip(g_screenQuad, quad, clipped) &&
            !SearchNode_Hides(filter, p->target->id))
            SearchNode_Extend(p->target, clipped);
    }

    SearchNode_BuildProjection(self);
    g_drawStamp++;
    self->drawStamp = g_drawStamp;
    if (self->method1 != NULL)
        SM_CALL(self->method1, SM_SLOT_CULL);
    if (self->method2 != NULL && self->method2 != self->method1)
        SM_CALL(self->method2, SM_SLOT_CULL);
    for (p = self->portals; p != NULL; p = p->next)
        SearchNode_Cull(p->target);
    if (self->showOutside != 0 && g_outsideNode != NULL &&
        (g_viewStamp == g_outsideNode->viewStamp) == 0) {
        g_outsideNode->viewStamp = g_viewStamp;
        SM_CALL(g_outsideNode->method1, SM_SLOT_CULL);
    }
    return 1;
}

/* 0x001a2c90 (520 B): the node is seen through quad too: its rectangle
   grows to hold it (from nothing on the view's first sight); when it
   grew, the nodes behind its portals are extended through the new
   opening. 0: it did not grow. */
static s32 SearchNode_Extend(SearchNode *self, const Vec2 *quad)
{
    SearchPortal *p = self->portals;
    Vec2 proj[8], clipped[8];                               /* (empty Vec2 ctors) */
    float minX, maxX, minY, maxY;
    s32 i;
    Vec2 *v;

    v = proj;
    do {
        Vec2_ctor(v);
        v++;
    } while (v < proj + 4);
    v = clipped;
    do {
        Vec2_ctor(v);
        v++;
    } while (v < clipped + 4);
    if (self->viewStamp != g_viewStamp) {
        self->minX = 3.4028235e38f;
        self->maxX = -3.4028235e38f;
        self->minY = 3.4028235e38f;
        self->maxY = -3.4028235e38f;
    }
    minX = self->minX;
    maxX = self->maxX;
    minY = self->minY;
    maxY = self->maxY;
    for (i = 0; i < 4; i++) {
        if (quad[i].x < minX)
            minX = quad[i].x;
        if (!(quad[i].x <= maxX))
            maxX = quad[i].x;
        if (quad[i].y < minY)
            minY = quad[i].y;
        if (!(quad[i].y <= maxY))
            maxY = quad[i].y;
    }
    if (minX == self->minX && maxX == self->maxX && minY == self->minY && maxY == self->maxY)
        return 0;
    self->minX = minX;
    self->maxX = maxX;
    self->minY = minY;
    self->maxY = maxY;
    self->viewStamp = g_viewStamp;
    for (; p != NULL; p = p->next) {
        if (Portal_Project(p->portal, proj, g_renderer->camera) &&
            Quad_Clip(quad, proj, clipped))
            SearchNode_Extend(p->target, clipped);
    }
    return 1;
}

/* 0x001a2ea0 (284 B): once a pass, a node seen gets its projection and
   runs its searches, then the nodes behind it. 0: already done. */
static s32 SearchNode_Cull(SearchNode *self)
{
    SearchPortal *p = self->portals;
    Vec2 quad[8], clipped[8];                               /* (empty Vec2 ctors, unused) */
    Vec2 *v;

    v = quad;
    do {
        Vec2_ctor(v);
        v++;
    } while (v < quad + 4);
    v = clipped;
    do {
        Vec2_ctor(v);
        v++;
    } while (v < clipped + 4);
    (void)quad;
    (void)clipped;
    if (self->drawStamp == g_drawStamp)
        return 0;
    self->drawStamp = g_drawStamp;
    if (self->viewStamp == g_viewStamp) {
        SearchNode_BuildProjection(self);
        if (self->method1 != NULL)
            SM_CALL(self->method1, SM_SLOT_CULL);
        if (self->method2 != NULL && self->method2 != self->method1)
            SM_CALL(self->method2, SM_SLOT_CULL);
        for (; p != NULL; p = p->next)
            SearchNode_Cull(p->target);
    }
    return 1;
}

/* 0x001a2fc0 (8 B) vtable slot 16 (Render3D): nothing (Render draws) */
s32 SearchNode_Render3D(SearchNode *self)
{
    (void)self;
    return 0;
}

/* the node seen this view (inlined) */
static inline int SearchNode_Seen(const SearchNode *n)
{
    return g_viewStamp == n->viewStamp;
}

/* 0x001a2fd0 (540 B): the nodes seen behind this one first (each once a
   pass, not those filter hides; their portals drawn too with
   g_drawPortals), then this one's searches behind its scissor (at
   g_drawDepth only, when set); the outside last, from the top call */
s32 SearchNode_Render(SearchNode *self, SearchNode *filter)
{
    SearchPortal *p;
    SearchNode *t;

    s_renderDepth++;
    if (s_renderDepth == 1)
        g_drawStamp++;
    self->drawStamp = g_drawStamp;
    self->scissor = SearchNode_BuildScissor(self, self->scissor);
    for (p = self->portals; p != NULL; p = p->next) {
        t = p->target;
        if (SearchNode_Seen(t) && t->drawStamp != g_drawStamp &&
            !SearchNode_Hides(filter, t->id)) {
            SearchNode_Render(p->target, filter);
            if (g_drawPortals != 0)
                VIRTUAL_CALL(p->portal, base.vptr, GO_SLOT_RENDER3D, void (*)(Portal *))(p->portal);
        }
    }
    if (g_drawDepth == 0 || s_renderDepth == g_drawDepth) {
        if (g_surfaceShaderList != NULL)
            g_surfaceShaderList->listPacket = (DmaTag *)self->scissor;
        if (self->method1 != NULL)
            SM_CALL(self->method1, SM_SLOT_DRAW);
        if (self->method2 != NULL && self->method2 != self->method1)
            SM_CALL(self->method2, SM_SLOT_DRAW);
    }
    if (s_renderDepth == 1 && g_outsideNode != NULL && SearchNode_Seen(g_outsideNode)) {
        if (*(void **)((u8 *)g_gameConfig + 0x14) != NULL)        /* the debug console */
            DebugConsole_Print(*(void **)((u8 *)g_gameConfig + 0x14), s_debugChannel,
                               "Render: NODE 'Environment'");
        SM_CALL(g_outsideNode->method1, SM_SLOT_DRAW);
    }
    s_renderDepth--;
    return 1;
}

/* 0x001a31f0 (1024 B): the scissor packet (made the first time) set to the
   node's rectangle in the camera's viewport */
static ScissorPacket *SearchNode_BuildScissor(SearchNode *self, ScissorPacket *pkt)
{
    Camera *cam;
    s32 x0, x1, y0, y1;

    if (pkt == NULL) {
        pkt = (ScissorPacket *)Mem_AllocAligned(0x40, sizeof(ScissorPacket), kFile, 487);
        memset(pkt, 0, sizeof(ScissorPacket));
        INIT_REF_TAG(&pkt->tag, 5);
        pkt->vif[0] = VIF_FLUSH;
        pkt->vif[1] = VIF_BASE(0);
        pkt->vif[2] = VIF_OFFSET(0);
        pkt->vif[3] = VIF_UNPACK_V4_32(3, 0x320);
        *(VU0Qword *)(&pkt->gif) = 0;
        pkt->gif.FLG = 0;                                   /* PACKED */
        pkt->gif.EOP = 1;
        pkt->gif.NREG = 2;
        pkt->gif.NLOOP = 1;
        pkt->gif.REGS0 = 0xe;                               /* A+D */
        pkt->gif.REGS1 = 0xe;
        pkt->reg1 = 0x40;                                   /* SCISSOR_1 */
        pkt->reg2 = 0x41;                                   /* SCISSOR_2 */
        pkt->vif2[0] = VIF_MSCAL(0);
        pkt->vif2[1] = 0;
        pkt->vif2[2] = 0;
        pkt->vif2[3] = 0;
    }

    /* the viewport (camera +0x1f0: x, y, w, h, unsigned) */
    cam = g_renderer->camera;
    x0 = (s32)((float)CAM_U32(cam, 0x1f0) + ((1.0f + self->minX) / 2.0f) * (float)CAM_U32(cam, 0x1f8));
    x1 = (s32)((float)CAM_U32(cam, 0x1f0) + ((1.0f + self->maxX) / 2.0f) * (float)CAM_U32(cam, 0x1f8));
    y0 = (s32)((float)CAM_U32(cam, 0x1f4) + ((1.0f - self->maxY) / 2.0f) * (float)CAM_U32(cam, 0x1fc));
    y1 = (s32)((float)CAM_U32(cam, 0x1f4) + ((1.0f - self->minY) / 2.0f) * (float)CAM_U32(cam, 0x1fc));
    pkt->scissor1 = pkt->scissor2 = (u64)(s64)x0 | ((u64)(s64)x1 << 16) | ((u64)(s64)y0 << 32) |
                                    ((u64)(s64)y1 << 48);
    return pkt;
}

/* 0x001a35f0 (180 B) vtable slot 17 (RenderPost3D): the nodes seen behind
   it, then its searches release their results */
s32 SearchNode_RenderPost3D(SearchNode *self)
{
    SearchPortal *p;

    for (p = self->portals; p != NULL; p = p->next) {
        if ((g_viewStamp == p->target->viewStamp) != 0)
            VIRTUAL_CALL(&(p->target)->base, vptr, GO_SLOT_RENDER_POST3D, void (*)(GameObject *))(
                &p->target->base);
    }
    if (self->method1 != NULL)
        SM_CALL(self->method1, SM_SLOT_END_SEARCH);
    if (self->method2 != NULL && self->method2 != self->method1)
        SM_CALL(self->method1, SM_SLOT_END_SEARCH);     /* (method1 again, as the original) */
    return 1;
}

/* 0x001a36b0 (76 B) id is among the hidden ones */
s32 SearchNode_Hides(SearchNode *self, s32 id)
{
    s32 i;

    for (i = 0; i < self->hiddenCount; i++)
        if (id == self->hidden[i])
            return 1;
    return 0;
}

/* 0x001a3700 (24 B) the node's projection from its rectangle */
static void SearchNode_BuildProjection(SearchNode *self)
{
    SearchNode_ViewProjection(self->minX, self->maxX, self->minY, self->maxY, self->proj);
}

/* 0x001a3720 (296 B): the camera's view times the frustum of the screen
   part l..r, b..t (in -1 .. 1) */
void SearchNode_ViewProjection(float l, float r, float b, float t, Vec4 *out)
{
    Camera *cam = g_renderer->camera;
    Vec4 frustum[4];
    float w, h;
    s32 i;

    h = CAM_F32(cam, 0x20c) * PolyTan(0.008726645f * CAM_F32(cam, 0x1e0));   /* near x tan(fov / 2) */
    w = h;
    h *= CAM_F32(cam, 0x208);
    Mat_Frustum(w * l, w * r, h * b, h * t, CAM_F32(cam, 0x20c), CAM_F32(cam, 0x210), frustum, 0);
#ifdef __MWERKS__
    VU0_MatMul(out, (const Vec4 *)((u8 *)cam + 0xc0), frustum);
#else
    const Vec4 *view = (const Vec4 *)((u8 *)cam + 0xc0);

    for (i = 0; i < 4; i++) {                               /* VU0: row i of view x frustum */
        out[i].x = frustum[0].x * view[i].x + frustum[1].x * view[i].y +
                   frustum[2].x * view[i].z + frustum[3].x * view[i].w;
        out[i].y = frustum[0].y * view[i].x + frustum[1].y * view[i].y +
                   frustum[2].y * view[i].z + frustum[3].y * view[i].w;
        out[i].z = frustum[0].z * view[i].x + frustum[1].z * view[i].y +
                   frustum[2].z * view[i].z + frustum[3].z * view[i].w;
        out[i].w = frustum[0].w * view[i].x + frustum[1].w * view[i].y +
                   frustum[2].w * view[i].z + frustum[3].w * view[i].w;
    }
#endif
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x00422040 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x00422058 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x00422068 */
static const void *SearchNode_typeinfo_bases[] = {           /* 0x00422070 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *SearchNode_typeinfo[2] = { "SearchNode", SearchNode_typeinfo_bases };          /* 0x00422088 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *SearchNode_vtable[] = {                 /* 0x004540c0 */
    (void *)SearchNode_typeinfo, 0, (void *)SearchNode_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)SearchNode_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)SearchNode_Render3D,
    (void *)SearchNode_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)SearchNode_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

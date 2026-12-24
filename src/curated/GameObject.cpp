/* GameObject.cpp - curated reconstruction of class GameObject (vtable
 * 0x4519a0 : BaseObject, 0x105b30-0x10705f, 32 functions), the node type of
 * the game's object tree.
 *
 * Children hang off firstChild as a doubly linked sibling list. A node's
 * events say which dispatches it handles; childEvents caches the union over
 * its subtree, so the default handlers below only walk the children of
 * subtrees that want the event. Edits to the tree are refused while
 * g_gameObjectTreeLocked is set.
 *
 * vtable 0x4519a0 (slot: function): 0 dtor, 1 AddRef, 2 Release, 3 RefCount,
 * 4 Deactivate, 5 DeactivateTree, 6 Activate, 7 ActivateTree, 8 OnDeactivate,
 * 9 OnActivate, 10 Self, 11 TickInactive, 12 Tick, 13 0x101e70 (return 1,
 * outside this TU), 14 PrepareGeom, 15 RenderPre3D, 16 Render3D,
 * 17 RenderPost3D, 18 Pause, 19 LostFocus, 20 Restore, 21 HandleEvent,
 * 22 KeyUp, 23 KeyDown, 24 HandlePacket, 25 Kill, 26 DumpHierarchy.
 * The event names come from the hierarchy dump's strings. The argument
 * types of HandleEvent, KeyUp, KeyDown and HandlePacket are not known yet.
 *
 * Every body was checked against the disassembly. Ghidra lost the float dt
 * of the ticks ($f12), the recursion arguments of Unlink/ReleaseSiblings,
 * and the root that Unlink passes to RecomputeEvents. This file replaces
 * the GameObject entries of the mislabeled stub Sound.cpp.
 */
#include "curated/game_object.h"
#include "curated/vtables.h"
#include "curated/vcall.h"

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
s32 g_gameObjectTreeLocked;                         /* 0x00461ca8 */
s32 g_gameObjectCount;                              /* 0x00461cb0 */

typedef struct MWTypeInfo {
    void       *field_0;
    const char *name;               /* +0x04 */
} MWTypeInfo;

extern const MWTypeInfo *__get_typeid(void *obj, int vptrOffset);  /* 0x0034d3a0: typeid(*obj) */
extern void *fopen(const char *path, const char *mode);             /* PSXFileIO_internal_0033f510 */
extern int   fclose(void *file);                                    /* FUN_0033fc70 */
extern int   fprintf(void *file, const char *fmt, ...);             /* FUN_0033fca0 */
extern u32   fwrite(const void *buf, u32 size, u32 count, void *file); /* FUN_0033fcd0 */
extern "C" char *strcpy(char *dst, const char *src);                    /* FUN_0036fa00 */
extern "C" char *strcat(char *dst, const char *src);                    /* FUN_0036f788 */
extern "C" u32   strlen(const char *s);                                 /* FUN_0036fb98 */
extern "C" int   snprintf(char *dst, u32 n, const char *fmt, ...);      /* FUN_001039d0 */
extern void  Mem_Delete(void *ptr);                                 /* FUN_00103e70 */

extern void *g_renderer;                        /* 0x00489038 */
/* waits for the renderer before an object that draws or ticks (vtable at +0x50, slot 0x24) */
#define RENDERER_SYNC() \
    (VIRTUAL_CALL_AT(0x50, 0x24, void (*)(void *, int))(g_renderer, 0))

#define LIVE(c)     (!((c)->bits.dead))
#define RUNNING(c)  (((c)->flags & GOFLAG_ACTIVE) && !((c)->bits.paused) && LIVE(c))
#define ENABLED(c)  (((c)->flags & GOFLAG_ACTIVE) && LIVE(c))

void GameObject_PropagateEvents(GameObject *self, u32 events);
u32  GameObject_RecomputeEvents(GameObject *self);
s32  GameObject_ReleaseSiblings(GameObject *self);
void GameObject_DumpNode(GameObject *self, void *file, u32 dumpFlags, s32 depth);

/* ============================================================ lifetime */

/* 0x00105b30 (216 B) GameObject::GameObject */
GameObject *GameObject_ctor(GameObject *self, int active)
{
    BaseObject_ctor(self);
    self->vptr = GameObject_vtable;
    self->field_28 = 0xff;
    self->prev = NULL;
    self->next = NULL;
    self->firstChild = NULL;
    self->parent = NULL;
    self->bits.active = active;
    self->bits.active2 = active;
    self->bits.paused = 0;
    self->bits.dead = 0;
    self->events = 0;
    self->childEvents = 0;
    g_gameObjectCount++;
    return self;
}

/* 0x00105c10 (116 B) GameObject::~GameObject (vtable slot 0) */
GameObject *GameObject_dtor(GameObject *self, short flag)
{
    if (self != NULL) {
        self->vptr = GameObject_vtable;
        g_gameObjectCount--;
        BaseObject_dtor(self, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* ========================================================== activation */

/* 0x00105c90 (96 B) vtable slot 8: passed on to the live children */
void GameObject_OnDeactivate(GameObject *self)
{
    GameObject *c;

    for (c = self->firstChild; c != NULL; c = c->next) {
        if (LIVE(c))
            GO_VCALL0(c, GO_SLOT_ON_DEACTIVATE);
    }
}

/* 0x00105cf0 (96 B) vtable slot 9: passed on to the live children */
void GameObject_OnActivate(GameObject *self)
{
    GameObject *c;

    for (c = self->firstChild; c != NULL; c = c->next) {
        if (LIVE(c))
            GO_VCALL0(c, GO_SLOT_ON_ACTIVATE);
    }
}

/* 0x00105d50 (64 B) vtable slot 4: clears the active bits, then OnDeactivate
   (a tail jump) */
void GameObject_Deactivate(GameObject *self)
{
    self->bits.active = 0;
    self->bits.active2 = 0;
    GO_VCALL0(self, GO_SLOT_ON_DEACTIVATE);
}

/* 0x00105d90 (64 B) vtable slot 6: sets the active bits, then OnActivate */
void GameObject_Activate(GameObject *self)
{
    self->bits.active = 1;
    self->bits.active2 = 1;
    GO_VCALL0(self, GO_SLOT_ON_ACTIVATE);
}

/* 0x00105dd0 (144 B) vtable slot 5: deactivates the whole subtree */
void GameObject_DeactivateTree(GameObject *self)
{
    GameObject *c;

    self->bits.active = 0;
    self->bits.active2 = 0;
    for (c = self->firstChild; c != NULL; c = c->next) {
        if (LIVE(c))
            GO_VCALL0(c, GO_SLOT_DEACTIVATE_TREE);
    }
}

/* 0x00105e60 (144 B) vtable slot 7: activates the whole subtree */
void GameObject_ActivateTree(GameObject *self)
{
    GameObject *c;

    self->bits.active = 1;
    self->bits.active2 = 1;
    for (c = self->firstChild; c != NULL; c = c->next) {
        if (LIVE(c))
            GO_VCALL0(c, GO_SLOT_ACTIVATE_TREE);
    }
}

/* ================================================================ tree */

/* 0x00105ef0 (64 B) adds events to the cached subtree masks up to the root */
void GameObject_PropagateEvents(GameObject *self, u32 events)
{
    self->childEvents |= events;
    if (self->parent != NULL)
        GameObject_PropagateEvents(self->parent, self->childEvents | self->events);
}

/* 0x00105f30 (104 B) rebuilds childEvents for the subtree; returns the
   subtree's full mask */
u32 GameObject_RecomputeEvents(GameObject *self)
{
    u32         events = 0;
    GameObject *c;

    for (c = self->firstChild; c != NULL; c = c->next)
        events |= GameObject_RecomputeEvents(c);
    self->childEvents = events;
    return self->childEvents | self->events;
}

/* 0x00105fa0 (172 B) appends child (and the siblings that follow it) to the
   children; child handles events. Returns child, or NULL while the tree is
   locked. */
GameObject *GameObject_AddChild(GameObject *self, GameObject *child, u32 events)
{
    GameObject *last, *c;

    if (g_gameObjectTreeLocked)
        return NULL;
    if (child != NULL) {
        if (self->firstChild == NULL) {
            self->firstChild = child;
            child->prev = NULL;
        } else {
            for (last = self->firstChild; last->next != NULL; last = last->next)
                ;
            last->next = child;
            child->prev = last;
        }
        for (c = child; c != NULL; c = c->next)
            c->parent = self;
        child->events = events;
        GameObject_PropagateEvents(child, child->childEvents);
    }
    return child;
}

/* 0x00106050 (188 B) takes the node (with its subtree) out of the tree and
   recomputes the masks from the old root */
int GameObject_Unlink(GameObject *self)
{
    GameObject *root;

    if (g_gameObjectTreeLocked)
        return 0;
    if (self->prev != NULL)
        self->prev->next = self->next;
    if (self->next != NULL)
        self->next->prev = self->prev;
    if (self->parent != NULL && self->parent->firstChild == self)
        self->parent->firstChild = self->next;
    for (root = self; root->parent != NULL; root = root->parent)
        ;
    GameObject_RecomputeEvents(root);
    self->parent = NULL;
    self->next = NULL;
    self->prev = NULL;
    return 1;
}

/* 0x00106110 (168 B) moves the node in front of sibling. The original never
   sets parent here, so after the Unlink it stays NULL and the propagation
   stops at the node. */
int GameObject_InsertBefore(GameObject *self, GameObject *sibling, u32 events)
{
    if (g_gameObjectTreeLocked)
        return 0;
    GameObject_Unlink(self);
    self->prev = sibling->prev;
    self->next = sibling;
    if (self->prev != NULL)
        self->prev->next = self;
    self->next->prev = self;
    if (sibling->parent != NULL && sibling->parent->firstChild == sibling)
        sibling->parent->firstChild = self;
    self->events = events;
    GameObject_PropagateEvents(self, self->childEvents);
    return 1;
}

/* 0x001061c0 (100 B) vtable slot 25: kills the subtree; dead objects get no
   more dispatches */
void GameObject_Kill(GameObject *self)
{
    GameObject *c;

    for (c = self->firstChild; c != NULL; c = c->next)
        GO_VCALL0(c, GO_SLOT_KILL);
    self->bits.dead = 1;
}

/* 0x00106230 (8 B) vtable slot 10 */
GameObject *GameObject_Self(GameObject *self)
{
    return self;
}

/* ========================================================== dispatches */

/* 0x00106240 (156 B) vtable slot 14 */
int GameObject_PrepareGeom(GameObject *self)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_PREPARE_GEOM) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (ENABLED(c) && (c->events & GOEVENT_PREPARE_GEOM)) {
                RENDERER_SYNC();
                GO_VCALL0(c, GO_SLOT_PREPARE_GEOM);
            }
        }
    }
    return 1;
}

/* 0x001062e0 (140 B) vtable slot 15 */
int GameObject_RenderPre3D(GameObject *self)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_RENDER_PRE3D) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (ENABLED(c) && (c->events & GOEVENT_RENDER_PRE3D))
                GO_VCALL0(c, GO_SLOT_RENDER_PRE3D);
        }
    }
    return 1;
}

/* 0x00106370 (156 B) vtable slot 16 */
int GameObject_Render3D(GameObject *self)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_RENDER3D) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (ENABLED(c) && (c->events & GOEVENT_RENDER3D)) {
                RENDERER_SYNC();
                GO_VCALL0(c, GO_SLOT_RENDER3D);
            }
        }
    }
    return 1;
}

/* 0x00106410 (156 B) vtable slot 17 */
int GameObject_RenderPost3D(GameObject *self)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_RENDER_POST3D) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (ENABLED(c) && (c->events & GOEVENT_RENDER_POST3D)) {
                RENDERER_SYNC();
                GO_VCALL0(c, GO_SLOT_RENDER_POST3D);
            }
        }
    }
    return 1;
}

/* 0x001064b0 (184 B) vtable slot 12: ticks the running children that want it */
int GameObject_Tick(GameObject *self, float dt)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_TICK) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (RUNNING(c) && (c->events & GOEVENT_TICK)) {
                RENDERER_SYNC();
                VIRTUAL_CALL(c, vptr, GO_SLOT_TICK, int (*)(GameObject *, float))(c, dt);
            }
        }
    }
    return 1;
}

/* 0x00106570 (168 B) vtable slot 11: the GOEVENT_TICK_INACTIVE dispatch. It
   still requires the child to be active. */
int GameObject_TickInactive(GameObject *self, float dt)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_TICK_INACTIVE) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (RUNNING(c) && (c->events & GOEVENT_TICK_INACTIVE))
                VIRTUAL_CALL(c, vptr, GO_SLOT_TICK_INACTIVE, int (*)(GameObject *, float))(c, dt);
        }
    }
    return 1;
}

/* 0x00106620 (184 B) vtable slot 18: sets this object's pause bit and passes
   it on */
int GameObject_Pause(GameObject *self, int paused)
{
    GameObject *c;

    self->bits.paused = paused;
    if (self->childEvents & GOEVENT_PAUSE) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (ENABLED(c) && (c->events & GOEVENT_PAUSE))
                VIRTUAL_CALL(c, vptr, GO_SLOT_PAUSE, int (*)(GameObject *, int))(c, paused);
        }
    }
    return 1;
}

/* 0x001066e0 (116 B) vtable slot 20: reaches inactive children too */
int GameObject_Restore(GameObject *self)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_RESTORE) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (LIVE(c))
                GO_VCALL0(c, GO_SLOT_RESTORE);
        }
    }
    return 1;
}

/* 0x00106760 (116 B) vtable slot 19: reaches inactive children too */
int GameObject_LostFocus(GameObject *self)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_LOST_FOCUS) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (LIVE(c))
                GO_VCALL0(c, GO_SLOT_LOST_FOCUS);
        }
    }
    return 1;
}

/* 0x001067e0 (144 B) vtable slot 21: offers the event to the active
   children until one takes it. The original does not test the child's own
   event bit. */
int GameObject_HandleEvent(GameObject *self, s32 event)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_EVENT) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (ENABLED(c) &&
                VIRTUAL_CALL(c, vptr, GO_SLOT_HANDLE_EVENT, int (*)(GameObject *, s32))(c, event))
                return 1;
        }
    }
    return 0;
}

/* 0x00106870 (164 B) vtable slot 22: first active child that takes the key */
int GameObject_KeyUp(GameObject *self, s32 a, s32 b)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_KEYUP) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (ENABLED(c) &&
                VIRTUAL_CALL(c, vptr, GO_SLOT_KEYUP, int (*)(GameObject *, s32, s32))(c, a, b))
                return 1;
        }
    }
    return 0;
}

/* 0x00106920 (164 B) vtable slot 23: first active child that takes the key */
int GameObject_KeyDown(GameObject *self, s32 a, s32 b)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_KEYDOWN) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if (ENABLED(c) &&
                VIRTUAL_CALL(c, vptr, GO_SLOT_KEYDOWN, int (*)(GameObject *, s32, s32))(c, a, b))
                return 1;
        }
    }
    return 0;
}

/* 0x001069d0 (216 B) vtable slot 24: first child that takes the packet. It
   tests GOFLAG_ACTIVE2 instead of GOFLAG_ACTIVE. */
int GameObject_HandlePacket(GameObject *self, s32 a, s32 b, s32 c3, s32 d, s32 e)
{
    GameObject *c;

    if (self->childEvents & GOEVENT_PACKET) {
        for (c = self->firstChild; c != NULL; c = c->next) {
            if ((c->bits.active2) && LIVE(c) &&
                VIRTUAL_CALL(c, vptr, GO_SLOT_HANDLE_PACKET, int (*)(GameObject *, s32, s32, s32, s32, s32))(c, a, b, c3, d, e))
                return 1;
        }
    }
    return 0;
}

/* ============================================================ release */

/* 0x00106ab0 (108 B) releases this node and every sibling after it (the
   last one first) */
s32 GameObject_ReleaseSiblings(GameObject *self)
{
    if (g_gameObjectTreeLocked)
        return 0;
    if (self->next != NULL)
        GameObject_ReleaseSiblings(self->next);
    if (self->prev != NULL)
        self->prev->next = NULL;
    self->next = NULL;
    return VIRTUAL_CALL(self, vptr, 0x10, s32 (*)(GameObject *))(self);
}

/* 0x00106b20 (160 B) vtable slot 2: releases the children, unlinks the node
   and drops a reference. Returns the count left (0 while the tree is
   locked). */
s32 GameObject_Release(GameObject *self)
{
    if (g_gameObjectTreeLocked)
        return 0;
    if (self->firstChild != NULL)
        GameObject_ReleaseSiblings(self->firstChild);
    if (self->prev != NULL)
        self->prev->next = self->next;
    if (self->next != NULL)
        self->next->prev = self->prev;
    if (self->parent != NULL && self->parent->firstChild == self)
        self->parent->firstChild = self->next;
    return BaseObject_Release(self);
}

/* ======================================================== debug dump */

/* 0x00106bc0 (840 B) writes one line per node: indent, class name (in
   parentheses when inactive), address and, with dumpFlags bit1, the event
   names. dumpFlags bit0 skips inactive nodes. */
void GameObject_DumpNode(GameObject *self, void *file, u32 dumpFlags, s32 depth)
{
    char        name[0x80], line[0x100], addr[0x1c];
    GameObject *c;
    s32         i;
    const MWTypeInfo *ti = __get_typeid(self, 8);
    char        indent[3] = "  ";

    strcpy(name, ti->name);
    if (file == NULL)
        return;
    line[0] = '\0';
    for (i = 0; i < depth; i++)
        strcat(line, indent);
    if (!(self->flags & GOFLAG_ACTIVE)) {
        if (dumpFlags & 1)
            return;
        strcat(line, "(");
        strcat(line, name);
        strcat(line, ")");
    } else {
        strcat(line, name);
    }
    strcat(line, ", 0x");
    snprintf(addr, 0x14, "%X", self);
    strcat(line, addr);
    if (dumpFlags & 2) {
        if (self->events == GOEVENT_ALL) {
            strcat(line, " Wants all events");
        } else if (self->events == 0) {
            strcat(line, " Wants nothing");
        } else {
            if (self->events & GOEVENT_TICK_INACTIVE) strcat(line, ", tick while inactive");
            if (self->events & GOEVENT_TICK)          strcat(line, ", wants tick");
            if (self->events & GOEVENT_RENDER_PRE3D)  strcat(line, ", wants RenderPre3D");
            if (self->events & GOEVENT_RENDER3D)      strcat(line, ", wants Render3D");
            if (self->events & GOEVENT_RENDER_POST3D) strcat(line, ", wants RenderPost3D");
            if (self->events & GOEVENT_PAUSE)         strcat(line, ", wants pause");
            if (self->events & GOEVENT_LOST_FOCUS)    strcat(line, ", wants lost focus");
            if (self->events & GOEVENT_RESTORE)       strcat(line, ", wants restore");
            if (self->events & GOEVENT_EVENT)         strcat(line, ", wants event handler");
            if (self->events & GOEVENT_KEYUP)         strcat(line, ", wants keyup");
            if (self->events & GOEVENT_KEYDOWN)       strcat(line, ", wants keydown");
            if (self->events & GOEVENT_PACKET)        strcat(line, ", wants packet handler");
            if (self->events & GOEVENT_PREPARE_GEOM)  strcat(line, ", wants prepare geom");
        }
    }
    strcat(line, "\r\n");
    fwrite(line, 1, strlen(line), file);
    for (c = self->firstChild; c != NULL; c = c->next)
        GameObject_DumpNode(c, file, dumpFlags, depth + 1);
}

/* 0x00106f10 (336 B) vtable slot 26: dumps the subtree to the first free
   Hierarchy<n>.txt */
void GameObject_DumpHierarchy(GameObject *self, const char *title, u32 dumpFlags, s32 depth)
{
    static s32 s_fileIndex = 0;     /* 0x00461cb8, set on first use */
    char       path[0x110];
    void      *f;

    snprintf(path, 0x104, "Hierarchy%d.txt", s_fileIndex);
    for (f = fopen(path, "r"); f != NULL; f = fopen(path, "r")) {
        fclose(f);
        s_fileIndex++;
        snprintf(path, 0x104, "Hierarchy%d.txt", s_fileIndex);
    }
    f = fopen(path, "w");
    if (f != NULL) {
        if (!(title == NULL))
        fprintf(f, "GameObject Hierarchy Dump (%s)\n\n", title);
    else
        fprintf(f, "GameObject Hierarchy Dump\n\n");
    GameObject_DumpNode(self, f, dumpFlags, depth);
    fclose(f);
    }
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041d9e0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041d9e8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041d9f8 */
s64 BaseObject_RefCount(struct BaseObject *);
int GameObject_Slot13(struct GameObject *);
void *GameObject_vtable[] = {                 /* 0x004519a0 */
    (void *)GameObject_typeinfo, 0, (void *)GameObject_dtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

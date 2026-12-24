/* game_object.h - BaseObject and GameObject, the roots of the engine's
 * object model, for the curated TUs.
 *
 * Kept outside include/classes/ so organize_readable does not treat it as a
 * class layout. Offsets are verified with offsetof assertions under ee-g++.
 */
#ifndef CURATED_GAME_OBJECT_H
#define CURATED_GAME_OBJECT_H

#include "curated/vcall.h"
#include "types.h"

/* p seen as its part at offset off, NULL kept: the code MW emits for a C++
   derived-to-base pointer conversion (the copy moves only when p is non-null;
   `p ? &p->m : NULL` compiles differently) */
inline void *Base_Of(void *p, u32 off)
{
    u8 *s = (u8 *)p;

    if (p != NULL)
        s += off;
    return s;
}
#define OFFSET_OF(T, m)         ((u32)&((T *)0)->m)

/* p converted to its base B at offset N the way C++ does it (MW's code for a
   derived-to-base conversion: the pointer copied, tested, and moved only when
   non-null), through a derived type that has N bytes before B. Base_Of's
   inline tests p itself; where the original tests the copy, this matches
   (LightEmitter_Place, QuadzillaCameraController_SetVehicle). UPCAST_M(p, m)
   is p's member m reached that way (`p ? &p->m : NULL` as an upcast). */
#ifdef __cplusplus
template <int N> struct UpcastPad { u8 pad_[N]; };
template <class B, int N> struct UpcastAt : UpcastPad<N>, B { };
#define UPCAST(B, N, p)         ((B *)(UpcastAt<B, (N)> *)(p))
#else
#define UPCAST(B, N, p)         ((B *)Base_Of((p), (N)))
#endif
#define UPCAST_M(p, m)          UPCAST(__typeof__((p)->m), OFFSET_OF(__typeof__(*(p)), m), (p))
/* p seen N bytes in as untyped memory, the same way (`p ? (u8 *)p + N : NULL`) */
#ifdef __cplusplus
struct UpcastByte { u8 b_; };
#define UPCASTV(N, p)           ((void *)UPCAST(UpcastByte, N, p))
/* the reverse, base to derived N bytes back (`p ? (u8 *)p - N : NULL`) */
#define DOWNCASTV(N, p)         ((void *)static_cast<UpcastAt<UpcastByte, (N)> *>((UpcastByte *)(p)))
#else
#define UPCASTV(N, p)           Base_Of((p), (N))
#define DOWNCASTV(N, p)         ((p) ? (void *)((u8 *)(p) - (N)) : NULL)
#endif

/* bit `bit` of byte `byte` (little-endian) of an integer lvalue x, as a 1-bit
   field: MWCC reads one with dsll32/dsrl32 (dsra32 when signed) and writes
   it with the masked store, where `x & mask` gives andi; the original's
   flags were bitfields */
typedef struct Bits8 {
    u8  b0 : 1; u8  b1 : 1; u8  b2 : 1; u8  b3 : 1; u8  b4 : 1; u8  b5 : 1; u8  b6 : 1; u8  b7 : 1;
} Bits8;
typedef struct SBits8 {
    s8  b0 : 1; s8  b1 : 1; s8  b2 : 1; s8  b3 : 1; s8  b4 : 1; s8  b5 : 1; s8  b6 : 1; s8  b7 : 1;
} SBits8;
#define BIT_OF(x, byte, bit)    (((Bits8 *)&(x))[byte].b##bit)

/* the float operations the original does inline: MWCC's intrinsics give
   abs.s, sqrt.s and rsqrt.s (a / sqrt(b)); ee-g++ calls the C functions */
#ifdef __MWERKS__
/* abs.s, sqrt.s and rsqrt.s: the original's inline asm (into $f8, stored
   through a local and read back; MWCC's own __s_abs/__sqrt/__rsqrt
   intrinsics allocate the register) */
/* MWCC's own intrinsics (abs.s/sqrt.s/rsqrt.s into an allocated register): the
   original uses them in four functions only */
#define FABSF_INTR(x)           __s_abs(x)
#define SQRTF_INTR(x)           __sqrt((x), 0.0f)
#define RSQRTF_INTR(a, b)       __rsqrt((a), (b))
static inline float FABSF(float x)
{
    float r;

    __asm__ __volatile__("abs.s $f8, %1\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(x) : "memory");
    return r;
}
static inline float SQRTF(float x)
{
    float r;

    __asm__ __volatile__("sqrt.s $f8, %1\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(x) : "memory");
    return r;
}
static inline float RSQRTF(float a, float b)
{
    float r;

    __asm__ __volatile__("rsqrt.s $f8, %1, %2\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(a), "f"(b) : "memory");
    return r;
}
/* |sqrt(x)| in one inline: its two temporaries allocated as the original's
   (inline locals go in reverse declaration order: the abs.s one below the
   sqrt.s one; FABSF(SQRTF(x)) puts them the other way; Training AtGoal) */
static inline float FABSF_SQRTF(float x)
{
    float s, a;

    __asm__ __volatile__("sqrt.s $f8, %1\n" "swc1 $f8, 0(%0)\n" : : "r"(&s), "f"(x) : "memory");
    __asm__ __volatile__("abs.s $f8, %1\n" "swc1 $f8, 0(%0)\n" : : "r"(&a), "f"(s) : "memory");
    return a;
}
#else
#define FABSF(x)                fabsf(x)
#define SQRTF(x)                sqrtf(x)
#define RSQRTF(a, b)            ((a) / sqrtf(b))
#define FABSF_SQRTF(x)          fabsf(sqrtf(x))
#define FABSF_INTR(x)           fabsf(x)
#define SQRTF_INTR(x)           sqrtf(x)
#define RSQRTF_INTR(a, b)       ((a) / sqrtf(b))
#endif
#ifndef FTOI_STORE
#ifdef __MWERKS__
/* float to int stored through a pointer: the original's inline asm (fixed
   $f8 and $t1; the variable lives on the stack, re-read at each use) */
#define FTOI_STORE(dst, f) \
    __asm__ __volatile__("cvt.w.s $f8, %1\n" "mfc1 $9, $f8\n" "nop\n" "sw $9, 0(%0)\n" \
                         : : "r"(&(dst)), "f"(f) : "memory")
#else
#define FTOI_STORE(dst, f) ((dst) = (s32)(f))
#endif
#endif
#ifndef FTOI_STORE_S
#ifdef __MWERKS__
/* FTOI_STORE as MWCC native asm: scheduled with the code around it, the
   destination's constant offset folded into the store */
static inline void FtoiStoreS_(s32 *p, float f)
{
    asm { cvt.w.s $f8, f; mfc1 $t1, $f8; sw $t1, 0(p) }
}
#define FTOI_STORE_S(dst, f)  FtoiStoreS_((s32 *)&(dst), (f))
#else
#define FTOI_STORE_S(dst, f)  ((dst) = (s32)(f))
#endif
#endif
#ifndef FTOI_STORE_F
#ifdef __MWERKS__
/* FTOI_STORE_S with the value first: the float is evaluated before the
   destination's address (PSXWater_Init, Sound3D_Compute) */
static inline void FtoiStoreF_(float f, s32 *p)
{
    asm { cvt.w.s $f8, f; mfc1 $t1, $f8; sw $t1, 0(p) }
}
#define FTOI_STORE_F(dst, f)  FtoiStoreF_((f), (s32 *)&(dst))
#else
#define FTOI_STORE_F(dst, f)  ((dst) = (s32)(f))
#endif
#endif
#if defined(CURATED_FTOI_STORE_N) && !defined(FTOI_STORE_N)  /* a TU opts in: the inline's mere
   presence changes MWCC's code for unrelated functions (UIWidgetOverlayText_Focus) */
#ifdef __MWERKS__
/* FTOI_STORE as MWCC native asm with the original's nop written out: the
   loop optimizations go on around it, as the GCC-style one's "memory"
   clobber stops them (ShaderDescriptor_GetFrame) */
static inline void FtoiStoreN_(s32 *p, float f)
{
    asm { cvt.w.s $f8, f; mfc1 $t1, $f8; nop; sw $t1, 0(p) }
}
#define FTOI_STORE_N(dst, f)  FtoiStoreN_((s32 *)&(dst), (f))
#else
#define FTOI_STORE_N(dst, f)  ((dst) = (s32)(f))
#endif
#endif
#ifndef CURATED_FTOI_N
#define CURATED_FTOI_N
#ifdef __MWERKS__
/* float to int left in a register as MWCC native asm: cvt.w.s through $f8,
   scheduled with the code around it (the original's cvt.w.s $f8 + mfc1
   without a store: QuadzillaLapTimeHistoryOverlay_Load) */
static inline s32 FtoiN_(float f)
{
    s32 r;

    asm { cvt.w.s $f8, f; mfc1 r, $f8 }
    return r;
}
#define FTOI_N(f) FtoiN_(f)
#else
#define FTOI_N(f) ((s32)(f))
#endif
#endif
#ifndef CURATED_FTOI
#define CURATED_FTOI
#ifdef __MWERKS__
/* float to int left in a register: the original's inline asm (cvt.w.s $f8) */
static inline s32 FTOI(float f)
{
    s32 r;

    __asm__ __volatile__("cvt.w.s $f8, %1\n" "mfc1 %0, $f8\n" : "=r"(r) : "f"(f));
    return r;
}
#else
#define FTOI(f) ((s32)(f))
#endif
#endif
#ifndef CURATED_FMINMAX
#define CURATED_FMINMAX
#ifdef __MWERKS__
/* float min/max: the original's inline asm (min.s/max.s into $f8, stored
   through a local and read back) */
static inline float FMIN(float a, float b)
{
    float r;

    __asm__ __volatile__("min.s $f8, %1, %2\n" "nop\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(a), "f"(b) : "memory");
    return r;
}
static inline float FMAX(float a, float b)
{
    float r;

    __asm__ __volatile__("max.s $f8, %1, %2\n" "nop\n" "swc1 $f8, 0(%0)\n" : : "r"(&r), "f"(a), "f"(b) : "memory");
    return r;
}
#else
#define FMIN(a, b) ((a) < (b) ? (a) : (b))
#define FMAX(a, b) ((a) > (b) ? (a) : (b))
#endif
#endif
#define SBIT_OF(x, byte, bit)   (((SBits8 *)&(x))[byte].b##bit)

/* types.h defines the C-style NULL ((void *)0), which C++ cannot assign to
   typed pointers */
#ifdef __cplusplus
#undef NULL
#define NULL 0
#endif

/* BaseObject (0x10 B): s64 refCount at +0, vptr at +8. Slot 0 dtor, slot 1
   AddRef (0x107460), slot 2 Release (0x107470, deletes through slot 0 at
   zero and returns the count left), slot 3 RefCount (0x101e80). */
typedef struct BaseObject {
    s64     refCount;               /* +0x0 1 after construction */
    void  **vptr;                   /* +0x8 */
} BaseObject;

#define BASEOBJECT_ADDREF(o)    (VIRTUAL_CALL((o), vptr, 0x0c, void (*)(void *))(o))
#define BASEOBJECT_RELEASE(o)   (VIRTUAL_CALL((o), vptr, 0x10, void (*)(void *))(o))

/* curated in BaseObject.cpp; void * because every class passes its own struct */
void *BaseObject_ctor(void *self);                                              /* 0x001073f0 */
void *BaseObject_dtor(void *self, short flag);                                  /* 0x00107410 */
s64   BaseObject_AddRef(void *self);                                            /* 0x00107460 */
s32   BaseObject_Release(void *self);                                           /* 0x00107470 */

/* Growable pointer array (ContainerList.h, 0x14 B); MW instantiates it per
   element type */
typedef struct ContainerList {
    s32     count;                  /* +0x00 */
    union {                         /* +0x04 */
        u32 flags;
        struct {
            u8  allocated : 1;      /* Init allocated the items */
        } bits;
    };
    void  **items;                  /* +0x08 */
    s32     growBy;                 /* +0x0c */
    s32     capacity;               /* +0x10 */
} ContainerList;

#ifdef __cplusplus
/* the containers' IsEmpty (inlined): a boolean value, (count ^ 0) < 1, that
   the caller then tests (PSXDialogue_Tick) */
template <class T> inline int Container_IsEmpty(const T *c) { return c->count == 0; }
#endif

/* s's first c (NULL: none): a hand strchr, the char read into a local (the
   original re-sign-extends it before each compare) */
static inline char *Str_FindChar(char *s, char c)
{
    char k;

    while ((k = *s) != '\0' && k != c)
        s++;
    return (k == c) ? s : NULL;
}

/* ContainerList<int> (PSXAudio.cpp emitted it) */
ContainerList *ContainerList_Int_ctor(ContainerList *self);                     /* 0x00151d60 */
int  ContainerList_Int_Init(ContainerList *self, s32 capacity, s32 growBy);     /* 0x00151d90 */
int  ContainerList_Int_Add(ContainerList *self, s32 item);                      /* 0x00151e10 */
int  ContainerList_Int_AddUnique(ContainerList *self, s32 item);                /* 0x00151e90 */
int  ContainerList_Int_Remove(ContainerList *self, s32 item);                   /* 0x00151f60 */
s32  ContainerList_Int_Get(ContainerList *self, s32 i);                         /* 0x00151fe0 */
void ContainerList_Int_Clear(ContainerList *self);                              /* 0x00152000 */
int  ContainerList_Int_Grow(ContainerList *self, s32 capacity);                 /* 0x00152280 */

/* GameObject (vtable 0x4519a0 : BaseObject, 0x30 B): a node of the game's
   object tree. Each object names the events it handles (events); the tree
   keeps, per node, the union of its subtree's events (childEvents), so a
   dispatch only descends into subtrees that want it. */
typedef struct GameObject {
    s64     refCount;               /* +0x00 BaseObject */
    void  **vptr;                   /* +0x08 */
    u8      pad0c[4];
    struct GameObject *prev;        /* +0x10 previous sibling */
    struct GameObject *next;        /* +0x14 next sibling */
    struct GameObject *firstChild;  /* +0x18 */
    struct GameObject *parent;      /* +0x1c */
    u32     events;                 /* +0x20 GOEVENT_* this object handles */
    u32     childEvents;            /* +0x24 union of the descendants' events */
    u8      field_28;               /* +0x28 0xff after construction */
    union {
        u8  flags;                  /* +0x29 GOFLAG_* as a byte */
        struct {                    /* the same bits as the original's fields: MWCC
                                       reads a 1-bit field with dsll32/dsrl32 */
            u8  active : 1;         /* GOFLAG_ACTIVE */
            u8  active2 : 1;        /* GOFLAG_ACTIVE2 */
            u8  paused : 1;         /* GOFLAG_PAUSED */
            u8  dead : 1;           /* GOFLAG_DEAD */
        } bits;
    };
} GameObject;

/* event bits, named after the hierarchy dump's strings (0x41d800-0x41d930) */
#define GOEVENT_TICK_INACTIVE   0x0001  /* "tick while inactive" (slot 11) */
#define GOEVENT_TICK            0x0002  /* "wants tick" (slot 12) */
#define GOEVENT_RENDER_PRE3D    0x0004  /* slot 15 */
#define GOEVENT_RENDER3D        0x0008  /* slot 16 */
#define GOEVENT_RENDER_POST3D   0x0010  /* slot 17 */
#define GOEVENT_PAUSE           0x0020  /* slot 18 */
#define GOEVENT_LOST_FOCUS      0x0040  /* slot 19 */
#define GOEVENT_RESTORE         0x0080  /* slot 20 */
#define GOEVENT_EVENT           0x0100  /* "wants event handler" (slot 21) */
#define GOEVENT_KEYUP           0x0200  /* slot 22 */
#define GOEVENT_KEYDOWN         0x0400  /* slot 23 */
#define GOEVENT_PACKET          0x0800  /* "wants packet handler" (slot 24) */
#define GOEVENT_PREPARE_GEOM    0x1000  /* slot 14 */
#define GOEVENT_ALL             0xffffffff

#define GOFLAG_ACTIVE           0x01    /* dispatch skips inactive objects (the dump
                                           shows them in parentheses) */
#define GOFLAG_ACTIVE2          0x02    /* set and cleared with ACTIVE; the packet
                                           dispatch checks this bit instead */
#define GOFLAG_PAUSED           0x04    /* Pause(1); ticks and RenderPre3D skip it */
#define GOFLAG_DEAD             0x08    /* Kill(); every dispatch skips it */

/* GameObject vtable slots (byte offsets in the vtable) */
#define GO_SLOT_DTOR            0x08    /* 0 (short flag) */
#define GO_SLOT_RELEASE         0x10    /* 2 BaseObject's Release */
#define GO_SLOT_DEACTIVATE      0x18    /* 4 */
#define GO_SLOT_DEACTIVATE_TREE 0x1c    /* 5 */
#define GO_SLOT_ACTIVATE        0x20    /* 6 */
#define GO_SLOT_ACTIVATE_TREE   0x24    /* 7 */
#define GO_SLOT_ON_DEACTIVATE   0x28    /* 8 */
#define GO_SLOT_ON_ACTIVATE     0x2c    /* 9 */
#define GO_SLOT_SELF            0x30    /* 10 */
#define GO_SLOT_TICK_INACTIVE   0x34    /* 11 (float dt) */
#define GO_SLOT_TICK            0x38    /* 12 (float dt) */
#define GO_SLOT_PREPARE_GEOM    0x40    /* 14 */
#define GO_SLOT_RENDER_PRE3D    0x44    /* 15 */
#define GO_SLOT_RENDER3D        0x48    /* 16 */
#define GO_SLOT_RENDER_POST3D   0x4c    /* 17 */
#define GO_SLOT_PAUSE           0x50    /* 18 (int paused) */
#define GO_SLOT_LOST_FOCUS      0x54    /* 19 */
#define GO_SLOT_RESTORE         0x58    /* 20 */
#define GO_SLOT_HANDLE_EVENT    0x5c    /* 21 */
#define GO_SLOT_KEYUP           0x60    /* 22 */
#define GO_SLOT_KEYDOWN         0x64    /* 23 */
#define GO_SLOT_HANDLE_PACKET   0x68    /* 24 */
#define GO_SLOT_KILL            0x6c    /* 25 */

#define GO_VCALL0(o, slot) (VIRTUAL_CALL((o), vptr, (slot), void (*)(GameObject *))(o))

extern s32 g_gameObjectTreeLocked;              /* 0x00461ca8: tree edits are refused */
extern s32 g_gameObjectCount;                   /* 0x00461cb0: live GameObjects */

GameObject *GameObject_ctor(GameObject *self, int active);                      /* 0x00105b30 */
GameObject *GameObject_dtor(GameObject *self, short flag);                      /* 0x00105c10 */
GameObject *GameObject_AddChild(GameObject *self, GameObject *child, u32 events); /* 0x00105fa0 */
int         GameObject_Unlink(GameObject *self);                                /* 0x00106050 */
int         GameObject_InsertBefore(GameObject *self, GameObject *sibling, u32 events); /* 0x00106110 */
GameObject *GameObject_Self(GameObject *self);                                  /* 0x00106230 */
void        GameObject_Deactivate(GameObject *self);                            /* 0x00105d50 */
void        GameObject_Activate(GameObject *self);                              /* 0x00105d90 */
void        GameObject_DeactivateTree(GameObject *self);                        /* 0x00105dd0 */
void        GameObject_ActivateTree(GameObject *self);                          /* 0x00105e60 */
int         GameObject_PrepareGeom(GameObject *self);                           /* 0x00106240 */
int         GameObject_RenderPre3D(GameObject *self);                           /* 0x001062e0 */
int         GameObject_Render3D(GameObject *self);                              /* 0x00106370 */
int         GameObject_Tick(GameObject *self, float dt);                        /* 0x001064b0 */
int         GameObject_KeyDown(GameObject *self, s32 a, s32 b);                 /* 0x00106920 */
int         GameObject_Pause(GameObject *self, int paused);                     /* 0x00106620 */
s32         GameObject_Release(GameObject *self);                               /* 0x00106b20 */

/* TypeRegistry (TypeRegistry.cpp, 8 B, no vtable): class names to small
   ids, kept in GameObject.field_28 and SearchableObject.field_2 */
typedef struct TypeRegistry {
    s32         count;              /* +0x0 */
    char      (*names)[0x80];       /* +0x4 */
#if defined(__cplusplus) && defined(CURATED_TYPE_REGISTRY_CLASS)
    /* the original's constructor (0x0016d6e0) and destructor (0x0016d6f0), compiled from Tokenizer_ctor /
       TypeRegistry_dtor (config/symbol_aliases.csv): the static initializer 0x0044d220 builds the registry.
       Only TypeRegistry.cpp declares them: in every TU the extra declarations shift a scheduling tie
       (UIWidgetOverlayText_Focus / _FillLines) */
    TypeRegistry();
    ~TypeRegistry();
#endif
} TypeRegistry;

extern TypeRegistry *g_typeRegistry;            /* 0x00404dd0 */

TypeRegistry *TypeRegistry_dtor(TypeRegistry *self, short flag);               /* 0x0016d6f0 */
u8          TypeRegistry_GetId(TypeRegistry *self, const char *name);           /* 0x0016d760 */


/* a vector set from its four components (inlined: the arguments are read
   last to first, as the original's setter) */
static inline float *Vec4Set_(float *v, float x, float y, float z, float w)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
    v[3] = w;
    return v;
}
#define VEC4_SET(p, x, y, z, w)  Vec4Set_((float *)(p), (x), (y), (z), (w))


/* three components set (inlined: the arguments are read last to first) */
static inline float *Vec3Set_(float *v, float x, float y, float z)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
    return v;
}
#define VEC3_SET(p, x, y, z)  Vec3Set_((float *)(p), (x), (y), (z))


/* x and y set (inlined: the arguments are read last to first) */
static inline float *Vec2Set_(float *v, float x, float y)
{
    v[0] = x;
    v[1] = y;
    return v;
}
#define VEC2_SET(p, x, y)  Vec2Set_((float *)(p), (x), (y))

#endif /* CURATED_GAME_OBJECT_H */

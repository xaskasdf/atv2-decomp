/* texture_cache.h - PSXTextureMapManager (TU PSXTextureMapManager.cpp),
 * the texture cache g_textureCache: the pool of 128 KB pages where textures
 * are packed in squares (a quadtree per page), the list of TextureMaps, and
 * the queue of VRAM readbacks its interrupt handlers serve. For the curated
 * TUs.
 */
#ifndef CURATED_TEXTURE_CACHE_H
#define CURATED_TEXTURE_CACHE_H

#include "curated/game_object.h"
#include "curated/psx_render.h"

/* TextureMapManager (vtable 0x4530d0 : GameObject, 0x44 B; TU
   TextureMapManager.cpp) */
typedef struct TextureMapManager {
    GameObject  base;               /* +0x00 */
    struct ManagedTextureGroup *group; /* +0x30 */
    void       *bufferA;            /* +0x34 */
    void       *bufferB;            /* +0x38 */
    u32         sizeA;              /* +0x3c */
    u32         sizeB;              /* +0x40 */
} TextureMapManager;

/* a node of a page's quadtree: a square of size x size 16-bit texels
   (0x18 B) */
typedef struct VramNode {
    u32         addr;               /* +0x00 its bytes in the page's buffer */
    u16         size;               /* +0x04 16 .. 256 */
    u8          flags;              /* +0x06 VRAMNODE_* */
    u8          pad07;
    struct VramNode *child[4];      /* +0x08 the quarters (NULL at 16) */
} VramNode;

#define VRAMNODE_FREE           0x01    /* the whole square is free */
#define VRAMNODE_FULL_SHIFT     1       /* bits 1-4: the quarters that are full */
#define VRAMNODE_FULL_MASK      0x1e
/* VramNode.flags as the original's bitfields */
typedef struct VramNodeBits {
    u8  free : 1;                   /* VRAMNODE_FREE */
    u8  full : 4;                   /* the quarters that are full */
    u8  rest : 3;
} VramNodeBits;
#define VRAMNODE_BITS(n)        ((VramNodeBits *)&(n)->flags)
#define VRAMNODE_FULL(n)        (VRAMNODE_BITS(n)->full)
#define VRAMNODE_SET_FULL(n, v) (VRAMNODE_BITS(n)->full = (v))

/* a page: 256 x 256 16-bit texels (128 KB) split by its quadtree (0x24 B) */
typedef struct VramPage {
    VramNode    root;               /* +0x00 root.addr is the buffer */
    u16         freeCount[5];       /* +0x18 free squares of 256, 128, 64, 32, 16 */
    u8          pad22[2];
} VramPage;

/* a slot of the pool: a texture level placed in a page (0x18 B) */
typedef struct TexCacheSlot {
    u32         addr;               /* +0x00 its square (or the pool's scratch) */
    VramPage   *page;               /* +0x04 */
    void       *level;              /* +0x08 */
    void       *tex;                /* +0x0c */
    s32         size;               /* +0x10 16 .. 256 */
    u8          loaded;             /* +0x14 */
    u8          used;               /* +0x15 */
    u8          touched;            /* +0x16 drawn since the last sweep */
    u8          frames;             /* +0x17 the frame bits it was drawn in */
} TexCacheSlot;

/* the pool (0x1824 B, at PSXTextureMapManager +0x13c) */
typedef struct TexCachePool {
    TexCacheSlot slots[256];        /* +0x0000 */
    u8         *scratch;            /* +0x1800 128 KB, used when no square is free */
    VramPage   *pages;              /* +0x1804 */
    s32         pageCount;          /* +0x1808 at least 12 */
    s32         lastSlot;           /* +0x180c the highest slot in use */
    s32         bytes;              /* +0x1810 pageCount << 17 */
    VramNode   *nodes;              /* +0x1814 every page's quadtree nodes (340 each) */
    u16         usedCount[5];       /* +0x1818 squares handed out, 256 .. 16 */
    u8          dirty;              /* +0x1822 */
    u8          pad1823;
} TexCachePool;

/* a VRAM readback the interrupt handlers serve (0x20 B) */
typedef struct VramReadback {
    s16         bufWidth;           /* +0x00 of the source (BITBLTBUF.SBW = bufWidth / 64) */
    s16         x;                  /* +0x02 */
    s16         y;                  /* +0x04 */
    s16         width;              /* +0x06 */
    s16         height;             /* +0x08 */
    u8          psm;                /* +0x0a */
    u8          pad0b;
    s16         sbp;                /* +0x0c */
    u8          pad0e[2];
    void       *dst;                /* +0x10 */
    void      (*done)(void *arg, void *dst);   /* +0x14 */
    void       *arg;                /* +0x18 */
    DmaTag     *next;               /* +0x1c the VIF1 chain to start next (END: none) */
} VramReadback;

/* the TextureMaps of a ManagedTextureGroup, linked through +0xa8/+0xac
   (0x10 B) */
typedef struct TexList {
    TextureMap *head;               /* +0x0 */
    TextureMap *tail;               /* +0x4 */
    TextureMap *cur;                /* +0x8 the walk's position */
    s32         count;              /* +0xc */
} TexList;

/* ManagedTextureGroup (vtable 0x455300 : BaseObject, 0x28 B; TU
   ManagedTextureGroup.cpp): the TextureMaps of a TextureMapManager */
typedef struct ManagedTextureGroup {
    u8          pad0[8];            /* BaseObject refCount */
    void      **vptr;               /* +0x08 */
    u8          pad0c[4];
    TexList     list;               /* +0x10 */
    s32         field_20;           /* +0x20 -1 */
    u8          pad24[4];
} ManagedTextureGroup;

ManagedTextureGroup *ManagedTextureGroup_ctor(ManagedTextureGroup *self);     /* 0x001d0780 */
void  ManagedTextureGroup_Add(ManagedTextureGroup *self, TextureMap *tex);     /* 0x001d0890 */
void  ManagedTextureGroup_Remove(ManagedTextureGroup *self, TextureMap *tex);  /* 0x001d08a0 */
void  ManagedTextureGroup_ResetLods(ManagedTextureGroup *self);                /* 0x001d08b0 */

#define GROUP_LIST(m)           ((m)->base.group->list)

#define TEXMAP_NEXT(t)          ((t)->next)
#define TEXMAP_PREV(t)          ((t)->prev)

/* a texture the frame needs (12 B, g_texRequests) */
typedef struct TexRequest {
    PSXTexMap  *tex;                /* +0x0 */
    TexLevel   *level;              /* +0x4 */
    TexCacheSlot *slot;             /* +0x8 */
} TexRequest;

/* a texture drawn in a frame, uploaded while the frame's chain runs
   (0x14 B) */
typedef struct TexDraw {
    PSXTexMap  *tex;                /* +0x00 */
    s32         buffer;             /* +0x04 0 .. 2 */
    s32         tbp;                /* +0x08 the buffer's texel block */
    s32         cbp;                /* +0x0c its CLUT block */
    TexCacheSlot *slot;             /* +0x10 the pool's square (16-bit textures) */
} TexDraw;

/* a list of draws (0x5004 B) */
typedef struct TexDrawList {
    TexDraw     draws[1024];        /* +0x0000 */
    s32         count;              /* +0x5000 */
} TexDrawList;

/* the two lists: one filled while the chain is built (Renderer.lastChain
   1: list[0]), the other uploaded while the chain built before runs
   (Renderer.curChain 1: list[0]) */
typedef struct TexDrawLists {
    s32         next;               /* +0x0000 the next draw to upload */
    TexDrawList list[2];            /* +0x0004 */
#ifdef __cplusplus
    /* the original's constructor (0x00175010, compiled from TexDrawLists_ctor; config/symbol_aliases.csv):
       the static initializer 0x0044d4a0 builds g_texDrawLists with it */
    TexDrawLists();
#endif
} TexDrawLists;

extern TexDrawLists g_texDrawLists;             /* 0x0048a390 */
extern TexRequest g_texRequests[];              /* 0x004943c0 */
extern s32   g_texRequestCount;                 /* 0x004973c8 */
extern s32   g_texDecodeIndex;                  /* 0x004973c0 the next request to decode */
extern s32   g_texDrawBuffer;                   /* 0x004943a8 the last draw's buffer */
extern PSXTexMap *g_texLastDrawn;               /* 0x004943a0 */
extern s32   g_texNeedFlush;                    /* 0x004943b0 a draw was added */

/* the three VRAM buffers non-pool textures rotate through (texel and CLUT
   blocks): 0x37f6/0x3aa0, 0x3aa4/0x3d4e, 0x3d52/0x3ffc */

/* a readback rectangle */
typedef struct VramRect {
    s32         x0, y0;             /* +0x0 */
    s32         x1, y1;             /* +0x8 exclusive */
} VramRect;

/* PSXTextureMapManager (vtable 0x453390 : TextureMapManager 0x4530d0, 0x150 B) */
typedef struct PSXTextureMapManager {
    TextureMapManager base;         /* +0x000 (0x44 B, padded to 0x48) */
    u8          pad48[8];
    DmaRenderItem items0;           /* +0x050 */
    TextureTransfer *readXfer;      /* +0x080 the readbacks' (and PSXVideoCard's) transfer */
    void       *uploads;            /* +0x084 a holder of a PacketBuffer (0x00187120) */
    void       *packets;            /* +0x088 a PacketBuffer */
    u8          pad8c[4];
    DmaRenderItem items1;           /* +0x090 */
    DmaRenderItem items2;           /* +0x0c0 */
    DmaRenderItem items3;           /* +0x0f0 */
    s32         curBuffer;          /* +0x120 0 .. 2 */
    s32         busy[3];            /* +0x124 a buffer a texture keeps for the frame */
    s32         field_130;          /* +0x130 */
    DmaTag     *pendingTag;         /* +0x134 the FLUSHA list's slot in the chain */
    s32         field_138;          /* +0x138 */
    TexCachePool *pool;             /* +0x13c */
    s32         field_140;          /* +0x140 */
    VramReadback *readbacks;        /* +0x144 */
    s16         readIndex;          /* +0x148 the one the handlers are on */
    s16         readCount;          /* +0x14a queued this frame */
    s16         readCapacity;       /* +0x14c 16 */
    u8          pad14e[2];
} PSXTextureMapManager;

extern PSXTextureMapManager *g_textureCache;    /* 0x0048a1c0 */

/* what the other TUs call (PSXTextureMapManager.cpp) */
void    PSXTextureMapManager_ReleaseTex(PSXTextureMapManager *self, PSXTexMap *tex);
void    PSXTextureMapManager_PoolChanged(PSXTextureMapManager *self);
void    PSXTextureMapManager_AddDraw(PSXTextureMapManager *self, PSXTexMap *tex);
s32     PSXTextureMapManager_Acquire(PSXTextureMapManager *self, PSXTexMap *tex);
void    PSXTextureMapManager_Release(PSXTextureMapManager *self, PSXTexMap *tex, s32 tbp);
DmaTag *PSXTextureMapManager_FlushLists(PSXTextureMapManager *self);
DmaTag *PSXTextureMapManager_QueueReadback(PSXTextureMapManager *self, u16 bufWidth,
                                           const VramRect *rect, u8 psm, s32 sbp, void *dst,
                                           void (*done)(void *, void *), void *arg);
void    PSXTextureMapManager_NewFrame(PSXTextureMapManager *self);
void    PSXTextureMapManager_RewindUploads(PSXTextureMapManager *self);
void    PSXTextureMapManager_ClearList(PSXTextureMapManager *self, s32 chain);
void    PSXTextureMapManager_Update(PSXTextureMapManager *self);

#endif /* CURATED_TEXTURE_CACHE_H */

/* DmaRenderItem.cpp - curated reconstruction of TU "DmaRenderItem.cpp"
 * (0x1274d0-0x127bcf, asserts at 0x41e460): DmaRenderItem (see
 * curated/psx_render.h), a list of VIF words grown as needed, which Close
 * turns into a DMA REF packet; BeginBlock/EndBlock bracket an UNPACK of
 * the qwords added between them to VU memory. The debug helpers' TU
 * (string 0x41e450) ends before it; EcoSystem.cpp follows at 0x127bd0.
 *
 * Checked against the disassembly.
 */
#include "curated/psx_render.h"

static const char kFile[] = "DmaRenderItem.cpp";

s32   g_dmaUnpackTag;                           /* 0x00463b50 */
static s32 s_unpackAddr;                        /* 0x00463b58 the next block's VU address */
s32   g_dmaUnpackCount;                         /* 0x00463b60 */
static u32 s_unpackFormat;                      /* 0x00463b68 the open block's vn/vl bits */

/* 0x001274d0 (28 B) */
DmaRenderItem *DmaRenderItem_ctor(DmaRenderItem *self)
{
    self->mode = -1;
    self->capacity = 0;
    self->used = 0;
    self->data = NULL;
    return self;
}

/* 0x001274f0 (104 B) */
DmaRenderItem *DmaRenderItem_dtor(DmaRenderItem *self, short flag)
{
    if (self != NULL) {
        if (self->data != NULL)
            Mem_Free(self->data, kFile, 47);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x00127560 (180 B) the list started over for an UNPACK mode, with room
   for words words (allocated the first time, grown after); the VU address
   back to 0 */
void DmaRenderItem_Init(DmaRenderItem *self, s32 mode, s32 words)
{
    self->mode = mode;
    memset(self, 0, 0x20);
    if (self->data == NULL) {
        self->capacity = words;
        self->data = (u32 *)Mem_AllocTemp(self->capacity * 4, kFile, 64);
    } else if (self->capacity < words) {
        self->capacity = words;
        self->data = (u32 *)Mem_Realloc(self->data, self->capacity * 4, kFile, 71);
    }
    self->used = 0;
    s_unpackAddr = 0;
    DmaRenderItem_Reset(self);
}

/* 0x00127620 (8 B) */
void DmaRenderItem_Close(DmaRenderItem *self)
{
    DmaRenderItem_End(self);
}

/* 0x00127630 (8 B) (empty in this build) */
void DmaRenderItem_Reset(DmaRenderItem *self)
{
}

/* 0x00127640 (108 B) the words padded with zeros to a qword and the tag
   made a REF to them */
void DmaRenderItem_End(DmaRenderItem *self)
{
    u32 *p;

    for (p = self->data + self->used; (u32)p & 0xf; p++)
        *p = 0;
    {
        u32 *d = self->data;

        self->tag.qwc = (p - d) >> 2;
    self->tag.pad2 = 0;
    self->tag.id = DMA_ID_REF;
        self->tag.addr = d;
    self->tag.vif[0] = 0;
    self->tag.vif[1] = 0;
    }
}

/* 0x001276b0 (112 B) a 4 x 4 matrix (4 qwords) */
void DmaRenderItem_AddMatrix(DmaRenderItem *self, const Vec4 *m)
{
    DmaRenderItem_Reserve(self, 16);
    g_dmaUnpackCount += 16;
    memcpy(self->data + self->used, m, 64);
    self->used += 16;
}

/* 0x00127720 (112 B) a qword (the same for each kind) */
void DmaRenderItem_AddSTQ(DmaRenderItem *self, const void *q)
{
    DmaRenderItem_Reserve(self, 4);
    g_dmaUnpackCount += 4;
    memcpy(self->data + self->used, q, 16);
    self->used += 4;
}

/* 0x00127790 (112 B) */
void DmaRenderItem_AddRGBAQ(DmaRenderItem *self, const void *q)
{
    DmaRenderItem_Reserve(self, 4);
    g_dmaUnpackCount += 4;
    memcpy(self->data + self->used, q, 16);
    self->used += 4;
}

/* 0x00127800 (112 B) an A+D pair */
void DmaRenderItem_AddAD(DmaRenderItem *self, const u64 *ad)
{
    DmaRenderItem_Reserve(self, 4);
    g_dmaUnpackCount += 4;
    memcpy(self->data + self->used, ad, 16);
    self->used += 4;
}

/* 0x00127870 (112 B) */
void DmaRenderItem_AddQword(DmaRenderItem *self, const void *q)
{
    DmaRenderItem_Reserve(self, 4);
    g_dmaUnpackCount += 4;
    memcpy(self->data + self->used, q, 16);
    self->used += 4;
}

/* 0x001278e0 (124 B) n words (counted as 4 in the open block, as the
   original) */
void DmaRenderItem_AddWords(DmaRenderItem *self, const void *src, s32 n)
{
    DmaRenderItem_Reserve(self, n);
    g_dmaUnpackCount += 4;
    memcpy(self->data + self->used, src, n * 4);
    self->used += n;
}

/* 0x00127960 (120 B) a block to UNPACK (format: the command's vn/vl bits)
   to VU address addr (-1: after the last block) opened: its word reserved
   and its index returned */
s32 DmaRenderItem_BeginBlock(DmaRenderItem *self, s32 addr, u32 format)
{
    s_unpackFormat = format;
    g_dmaUnpackCount = 0;
    g_dmaUnpackTag = self->used;
    if (addr == -1)
        addr = s_unpackAddr;
    s_unpackAddr = addr;
    DmaRenderItem_Reserve(self, 1);
    self->used++;
    return self->used - 1;
}

/* 0x001279e0 (232 B) the open block's UNPACK written (its qwords, 256 as
   0; FLG in mode 1, nothing in other modes) and the VU address moved past
   it */
void DmaRenderItem_EndBlock(DmaRenderItem *self)
{
    s32 qwc = (g_dmaUnpackCount + 3) / 4;

    if (self->mode == 0)
        self->data[g_dmaUnpackTag] = (s_unpackFormat | 0x60) << 24 |
                                     (s_unpackAddr | (qwc == 0x100 ? 0 : qwc) << 16);
    else if (self->mode == 1)
        self->data[g_dmaUnpackTag] = (s_unpackFormat | 0x60) << 24 |
                                     (s_unpackAddr | 0x8000 | (qwc == 0x100 ? 0 : qwc) << 16);
    s_unpackAddr += qwc;
}

/* 0x00127ad0 (96 B) room for n more words (grown by 0x80 words, once) */
void DmaRenderItem_Reserve(DmaRenderItem *self, s32 n)
{
    if (self->used + n > self->capacity) {
        self->capacity += 0x80;
        self->data = (u32 *)Mem_Realloc(self->data, self->capacity * 4, kFile, 292);
    }
}

/* 0x00127b30 (140 B) (Reserve inlined) */
void DmaRenderItem_AddWord(DmaRenderItem *self, u32 word)
{
    if (self->used + 1 > self->capacity) {
        self->capacity += 0x80;
        self->data = (u32 *)Mem_Realloc(self->data, self->capacity * 4, kFile, 292);
    }
    self->data[self->used] = word;
    self->used++;
}

/* 0x00127bc0 (12 B) an MSCAL 0x10 */
void DmaRenderItem_AddMscal(DmaRenderItem *self)
{
    DmaRenderItem_AddWord(self, VIF_MSCAL(0x10));
}

// cc: 2.9+2.96 -O2 -G0
/* libmpeg: the output of an image: copy or colour conversion by the IPU, time stamps, and the DMA of the references */
#include "mpeg.h"
#include "../include/kernel.h"

extern int AddDmacHandler2(int cause, int (*handler)(int channel, void *arg, void *addr), int next, void *arg); /* 0x00359ec0 */
extern int EnableDmac(int cause); /* 0x0035adb8 */
extern void _sendIpuCommand(MpegSys *sys, u_int cmd);
extern int _dispatchMpegCallback(sceMpeg *mp, void *cbdata);
extern void _Error(MpegSys *sys, char *msg);
extern int _isOutSizeOK(MpegSys *sys, RefImage *image);
extern u_int s_fieldsOfPicture[16]; /* 0x004108d8 */
u_long s_refTags[64]; /* 0x004fd800 */

#define ExitHandler() do { sync_memory(); interrupts_on(); } while (0)
#define IPU_BUSY ((int)HW_READ32(IPU_CTRL) < 0)

typedef struct {            /* state of the conversion of a large image, shared with the handler of channel 3 */
    volatile int count;     /*  0 pieces done */
    int error;              /*  4 */
    int rest;               /*  8 macroblocks */
    u_int addr;             /* 12 */
    int total;              /* 16 pieces */
} CscOut;

typedef struct {            /* the image still to send, shared with the handler of channel 4 */
    u_int qwc;              /*  0 */
    u_int addr;             /*  4 */
} CscIn;

void _csc_storeRefImage(MpegSys *sys, RefImage *image);

/* 0x00356018 (656 B) copies the image to the user's buffer, a column of macroblocks at a time, through the scratchpad */
void _cpr8(MpegSys *sys, RefImage *image)
{
    u_int src = PHYS(image->addr);
    int srcSize, dstSize, nField;
    u_int dst = PHYS(sys->image);
    int qwc;
    int i, j, intr;

    if (sys->structure == 3 || sys->imageHeight == 0) {
        srcSize = image->mbHeight * 384;
        qwc = srcSize >> 4;
        if (sys->imageHeight)
            dstSize = (sys->imageHeight >> 4) * 384;
        else
            dstSize = srcSize;
        nField = 1;
    } else {
        srcSize = (image->mbHeight >> 1) * 384;
        qwc = srcSize >> 4;
        dstSize = (sys->imageHeight >> 4) * 192;
        nField = 2;
    }
    for (i = 0; i < nField; i++) {
        u_int d = dst;
        for (j = 0; j < image->mbWidth; j++) {
            intr = DIntr();
            HW_WRITE32(D9_SADR, 0);
            HW_WRITE32(D9_MADR, src);
            HW_WRITE32(D9_QWC, qwc);
            HW_WRITE32(D9_CHCR, 0x101);
            if (intr)
                EIntr();
            while (HW_READ32(D9_CHCR) & 0x100)
                ;
            intr = DIntr();
            HW_WRITE32(D8_SADR, 0);
            HW_WRITE32(D8_MADR, d);
            HW_WRITE32(D8_QWC, qwc);
            HW_WRITE32(D8_CHCR, 0x100);
            if (intr)
                EIntr();
            while (HW_READ32(D8_CHCR) & 0x100)
                ;
            while (HW_READ32(D8_QWC))
                ;
            d += dstSize;
            src += srcSize;
        }
        dst += sys->imageSize * 192;
    }
}

/* 0x003562a8 (40 B) */
void _markOutput(MpegSys *sys)
{
    if (sys->started != 2) {
        sys->started = 2;
        sys->firstFrame = sys->frameNo;
    }
    sys->done = 1;
}

/* 0x003562d0 (400 B) the time stamps of an image, extrapolated when the stream has none, and its flags */
void _getPtsDtsFlags(MpegSys *sys, RefImage *image, s64 *pts, s64 *dts, u_long *flags)
{
    if (sys->ptsEnabled && image->pts < 0 && sys->lastPts >= 0) {
        int fields = sys->ptsFields;
        int odd = (fields & 1) * (sys->ptsStep & 1) * (sys->ptsOdd & 1);
        *pts = sys->lastPts + ((int)((sys->ptsStep * fields) >> 1) + odd);
        if ((fields & 1) * (sys->ptsStep & 1))
            sys->ptsOdd++;
    } else {
        *pts = image->pts;
    }
    if (sys->newPtsState == 2 && sys->newPts >= 0) {
        *pts = sys->newPts;
        sys->newPtsState = 0;
        sys->newPts = -1;
    }
    *dts = image->dts;
    *flags = ((u_long)image->progressiveSeq << 8) | ((u_long)image->progressiveFrame << 7) | ((u_long)image->topFieldFirst << 6)
           | ((u_long)image->repeatFirstField << 5) | ((u_long)image->structure << 3) | (u_long)image->codingType;
}

/* 0x00356460 (272 B) outputs a frame */
void _dispRefImage(MpegSys *sys, RefImage *image, int frameNo)
{
    _getPtsDtsFlags(sys, image, &sys->mp->pts, &sys->mp->dts, &sys->mp->flags);
    sys->lastPts = sys->mp->pts;
    sys->ptsFields = s_fieldsOfPicture[(int)(sys->mp->flags >> 5) & 0xf];
    sys->outWidth = image->displayWidth;
    sys->outHeight = image->displayHeight;
    sys->out180[0] = image->centerH[0];
    sys->out180[1] = image->centerH[1];
    sys->out180[2] = image->centerH[2];
    sys->out180[3] = image->centerV[0];
    sys->out180[4] = image->centerV[1];
    sys->out180[5] = image->centerV[2];
    if (_isOutSizeOK(sys, image) && image->valid == 1) {
        if (sys->convert)
            _csc_storeRefImage(sys, image);
        else
            _cpr8(sys, image);
        _markOutput(sys);
    }
}

/* 0x00356570 (440 B) outputs a pair of fields */
void _dispRefImageField(MpegSys *sys, RefImage *top, RefImage *bottom, int frameNo)
{
    RefImage *first, *second;
    int flag = 0;

    if (sys->structure == 2) {
        first = top;
        second = bottom;
        flag = 0x40;
    } else {
        first = bottom;
        second = top;
    }
    _getPtsDtsFlags(sys, first, &sys->mp->pts, &sys->mp->dts, &sys->mp->flags);
    sys->lastPts = sys->mp->pts;
    sys->ptsFields = 1;
    _getPtsDtsFlags(sys, second, &sys->mp->pts2nd, &sys->mp->dts2nd, &sys->mp->flags2nd);
    sys->lastPts = sys->mp->pts2nd;
    sys->ptsFields = 1;
    sys->mp->flags |= flag;
    sys->mp->flags2nd |= flag;
    sys->outWidth = first->displayWidth;
    sys->outHeight = first->displayHeight;
    sys->out180[0] = first->centerH[0];
    sys->out180[1] = second->centerH[1];
    sys->out180[3] = first->centerV[0];
    sys->out180[4] = second->centerV[1];
    if (_isOutSizeOK(sys, top) && top->valid == 1 && bottom->valid == 1) {
        top->mbHeight <<= 1;
        if (sys->convert)
            _csc_storeRefImage(sys, top);
        else
            _cpr8(sys, top);
        top->mbHeight >>= 1;
        _markOutput(sys);
    }
}

/* 0x00356728 (368 B) brings the reference macroblocks of the current motion compensation to the scratchpad */
void dmaRefImage(MpegSys *sys)
{
    u_long *tag = (u_long *)(PHYS(s_refTags) | 0x20000000);
    int n = sys->mc[sys->sprIndex].nRef;
    int i, intr;

    i = 0;
    if (n > 0) do {
        u_int left = PHYS(sys->mc[sys->sprIndex].left[i]);
        u_int right = PHYS(sys->mc[sys->sprIndex].right[i]);
        int id = 3;
        if (i == n - 1)
            id = 0;
        tag[0] = ((u_long)left << 32) | 0x30000030;
        tag[2] = ((u_long)right << 32) | ((u_long)id << 28) | 0x30;
        tag += 4;
    } while (++i < n);
    intr = DIntr();
    sync_memory();
    HW_WRITE32(D9_SADR, sys->mc[sys->sprIndex].spr);
    HW_WRITE32(D9_TADR, (u_int)s_refTags);
    HW_WRITE32(D9_QWC, 0);
    HW_WRITE32(D9_CHCR, 0x105);
    if (intr)
        EIntr();
}

/* 0x00356898 (136 B) the IPU's output goes to the scratchpad */
void receiveDataFromIPU(u_int addr, int size)
{
    int intr = DIntr();

    HW_WRITE32(D3_MADR, PHYS(addr) | 0x80000000);
    HW_WRITE32(D3_QWC, size >> 4);
    HW_WRITE32(D3_CHCR, 0x100);
    if (intr)
        EIntr();
}

/* 0x00356920 (296 B) converts up to 1023 macroblocks to RGB32 */
void _doCSC(MpegSys *sys, u_int addr, int nmb)
{
    CbData cb;
    int intr;

    while (IPU_BUSY)
        ;
    intr = DIntr();
    HW_WRITE32(D3_MADR, PHYS(addr));
    HW_WRITE32(D3_QWC, nmb << 6);
    HW_WRITE32(D3_CHCR, 0x100);
    if (intr)
        EIntr();
    _sendIpuCommand(sys, nmb | 0x70000000);
    cb.type = CB_BACKGROUND;
    _dispatchMpegCallback(sys->mp, &cb);
    while ((HW_READ32(D3_CHCR) >> 8) & 1)
        ;
    while (IPU_BUSY)
        ;
}

/* 0x00356a48 (320 B) end of a piece of the output: starts the next one */
int _ch3dmaCSC(int channel, void *arg, void *addr)
{
    CscOut *out = arg;
    int last;

    HW_WRITE32(D_STAT, 8);
    out->count++;
    if (HW_READ32(D3_QWC) || (HW_READ32(D3_CHCR) & 0x100)) {
        out->error = 1;
        return 0;
    }
    last = out->total - 1;
    if (out->count < last) {
        HW_WRITE32(D3_MADR, out->addr);
        HW_WRITE32(D3_QWC, 1023 * 64);
        HW_WRITE32(D3_CHCR, 0x100);
        HW_WRITE32(IPU_CMD, 0x70000000 | 1023);
        out->addr = PHYS(out->addr + 1023 * 1024);
    } else if (out->count == last) {
        out->rest -= out->count * 1023;
        HW_WRITE32(D3_MADR, out->addr);
        HW_WRITE32(D3_QWC, out->rest * 64);
        HW_WRITE32(D3_CHCR, 0x100);
        HW_WRITE32(IPU_CMD, 0x70000000 | out->rest);
    }
    ExitHandler();
    return 0;
}

/* 0x00356b88 (448 B) converts any number of macroblocks, 1023 at a time */
void _doCSC2(MpegSys *sys, u_int addr, int nmb)
{
    CbData cb;
    CscOut out;
    int intr, id;
    int perStep = 1023;
    u_int next = PHYS(addr + perStep * 1024);
    int total = nmb / perStep + 1;

    out.error = 0;
    out.count = 0;
    out.rest = nmb;
    out.addr = next;
    out.total = total;
    while (IPU_BUSY)
        ;
    id = AddDmacHandler2(3, _ch3dmaCSC, 0, &out);
    HW_WRITE32(D_STAT, 8);
    EnableDmac(3);
    intr = DIntr();
    HW_WRITE32(D3_MADR, PHYS(addr));
    HW_WRITE32(D3_QWC, perStep * 64);
    HW_WRITE32(D3_CHCR, 0x100);
    if (intr)
        EIntr();
    HW_WRITE32(IPU_CMD, 0x70000000 | perStep);
    cb.type = CB_BACKGROUND;
    _dispatchMpegCallback(sys->mp, &cb);
    while (out.count < out.total)
        ;
    if (out.error)
        _Error(sys, "CSC handler error\n");
    while (IPU_BUSY)
        ;
    DisableDmac(3);
    RemoveDmacHandler(3, id);
}

/* 0x00356d48 (208 B) end of a piece of the input: sends the next one */
int _ch4dma(int channel, void *arg, void *addr)
{
    CscIn *in = arg;

    HW_WRITE32(D_STAT, 0x10);
    if (in->qwc == 0)
        return 1;
    if (in->qwc > 0xffff) {
        HW_WRITE32(D4_MADR, in->addr);
        HW_WRITE32(D4_QWC, 0xffff);
        HW_WRITE32(D4_CHCR, 0x101);
        in->addr = PHYS(in->addr + 0xffff0);
        in->qwc -= 0xffff;
    } else {
        HW_WRITE32(D4_MADR, in->addr);
        HW_WRITE32(D4_QWC, in->qwc);
        HW_WRITE32(D4_CHCR, 0x101);
        in->qwc = 0;
    }
    ExitHandler();
    return 0;
}

/* 0x00356e18 (648 B) converts an image to RGB32 in the user's buffer */
void _csc_storeRefImage(MpegSys *sys, RefImage *image)
{
    CbData cb;
    CscIn in;
    int nmb = image->mbWidth * image->mbHeight;
    int intr, id;

    cb.type = CB_STOPDMA;
    _dispatchMpegCallback(sys->mp, &cb);
    if (HW_READ32(IPU_CTRL) & 0x4000)
        HW_WRITE32(IPU_CTRL, 0x40000000);
    while (IPU_BUSY)
        ;
    _sendIpuCommand(sys, 0);
    while (IPU_BUSY)
        ;
    in.addr = PHYS(image->addr);
    in.qwc = nmb * 24;
    if (in.qwc > 0xffff) {
        id = AddDmacHandler2(4, _ch4dma, 0, &in);
        HW_WRITE32(D_STAT, 0x10);
        EnableDmac(4);
        intr = DIntr();
        HW_WRITE32(D4_MADR, in.addr);
        HW_WRITE32(D4_QWC, 0xffff);
        HW_WRITE32(D4_CHCR, 0x101);
        if (intr)
            EIntr();
        in.addr = PHYS(in.addr + 0xffff0);
        in.qwc -= 0xffff;
        if (nmb < 1024)
            _doCSC(sys, sys->image, nmb);
        else
            _doCSC2(sys, sys->image, nmb);
        DisableDmac(4);
        RemoveDmacHandler(4, id);
    } else {
        intr = DIntr();
        HW_WRITE32(D4_MADR, PHYS(image->addr));
        HW_WRITE32(D4_QWC, in.qwc);
        HW_WRITE32(D4_CHCR, 0x101);
        if (intr)
            EIntr();
        in.qwc = 0;
        if (nmb < 1024)
            _doCSC(sys, sys->image, nmb);
        else
            _doCSC2(sys, sys->image, nmb);
    }
    cb.type = CB_RESTARTDMA;
    _dispatchMpegCallback(sys->mp, &cb);
}

// cc: 2.9+2.96 -O2 -G0
/* libmpeg: feeding the IPU, the sequence header with its extensions, and the reference images */
#include "mpeg.h"
#include "../include/kernel.h"

extern int _dispatchMpegCallback(sceMpeg *mp, void *cbdata);
extern void _Error(MpegSys *sys, char *msg);
extern u_int _nextBit(MpegSys *sys, int n);
extern void _waitIpuIdle(MpegSys *sys);
extern void _sendIpuCommand(MpegSys *sys, u_int cmd);
extern void _extensionAndUserData(MpegSys *sys);
extern void _ipuSetMPEG1(int on);
extern void *_workAlloc(MpegSys *sys, WorkArea *w, u_int size, u_int align); /* 0x003586f0 */
extern void _workRelease(WorkArea *w); /* 0x003586e0 */
extern u_char s_intraQM[64]; /* 0x004109c0 */
extern u_char s_nonIntraQM[64]; /* 0x00410a00 */

void _initSeq(sceMpeg *mp);
void _initRefImages(RefImage *f0, RefImage *f1, RefImage *f2, RefImage *t0, RefImage *t1, RefImage *t2,
                    RefImage *b0, RefImage *b1, RefImage *b2, MacroBlock *buf0, MacroBlock *buf1, MacroBlock *buf2, int width, int height);
void _setDefaultQM(MpegSys *sys, u_int cmd, u_char *qm);

/* an image is written past the data cache */
#define IMAGE_ADDR(a) (PHYS(a) | 0x20000000)

/* 0x00358e68 (256 B) starts a DMA chain of up to 0xfff40 bytes per tag to the IPU */
void _sendDataToIPU(MpegSys *sys, u_int addr, int size)
{
    u_long *tag = (u_long *)(((u_int)sys->tags + 15) / 16 * 16);
    u_int top = (u_int)tag;
    int intr;

    while (size > 0) {
        int n = 0xfff40 < size ? 0xfff40 : size;
        int id = 0;
        u_int madr = PHYS(addr);
        size -= n;
        if (size != 0)
            id = 3;
        *tag = ((u_long)madr << 32) | ((u_long)id << 28) | (u_int)((n + 15) / 16);
        sync_memory();
        addr += n;
        tag += 2;
    }
    FlushCache(0);
    intr = DIntr();
    HW_WRITE32(D4_TADR, PHYS(top));
    HW_WRITE32(D4_QWC, 0);
    HW_WRITE32(D4_CHCR, 0x105);
    if (intr)
        EIntr();
}

/* 0x00358f68 (32 B) */
int _RefImageInit(RefImage *image, int width, int height)
{
    image->width = width;
    image->height = height;
    image->mbWidth = width >> 4;
    image->mbHeight = height >> 4;
    return 1;
}

/* 0x00358f88 (296 B) sequence_header() */
void _sequenceHeader(MpegSys *sys)
{
    u_int v;

    sys->firstField = 0;
    v = _nextBit(sys, 32);
    sys->hsize = v >> 20;
    sys->vsize = (v >> 8) & 0xfff;
    if (sys->vsize > 2800)
        _Error(sys, "vertical size > 2800");
    v = _nextBit(sys, 30);
    sys->bitRate = v >> 12;
    sys->vbvSize = (v >> 1) & 0x3ff;
    if ((sys->loadIntraQM = _nextBit(sys, 1))) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, 0x50000000);
        _waitIpuIdle(sys);
    } else {
        _setDefaultQM(sys, 0x50000000, s_intraQM);
    }
    if ((sys->loadNonIntraQM = _nextBit(sys, 1))) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, 0x58000000);
        _waitIpuIdle(sys);
    } else {
        _setDefaultQM(sys, 0x58000000, s_nonIntraQM);
    }
    _extensionAndUserData(sys);
    _initSeq(sys->mp);
}

/* The original has a test here whose two outcomes are the same. The compiler folded it, so the machine code keeps no trace of WHAT was
   tested, only that it was an equality of the new width or height with a constant (or of one with the other): "width == 720" is a guess */
/* 0x003590b0 (680 B) allocates the reference images when the size of the picture changes */
void _initSeq(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;
    int width, height;

    if (!sys->isMpeg2) {
        sys->structure = 3;
        sys->progressiveSeq = 1;
        sys->chromaFormat = 1;
        sys->progressiveFrame = 1;
        sys->framePredFrameDct = 1;
        sys->matrixCoeff = 5;
    }
    sys->mbWidth = (sys->hsize + 15) >> 4;
    sys->mbHeight = sys->isMpeg2 && !sys->progressiveSeq ? ((sys->vsize + 31) >> 5) << 1 : (sys->vsize + 15) >> 4;
    height = sys->mbHeight << 4;
    width = sys->mbWidth << 4;
    if (width != mp->width || height != mp->height) {
        u_int size, mbSize = 384;

        if (width == 720)
            mbSize = 384;
        size = width * (height * mbSize) / 256;
        mp->width = width;
        mp->height = height;
        _workRelease(&sys->work);
        sys->refBuf[0] = _workAlloc(sys, &sys->work, size, 64);
        sys->refBuf[1] = _workAlloc(sys, &sys->work, size, 64);
        sys->refBuf[2] = _workAlloc(sys, &sys->work, size, 64);
        _initRefImages(&sys->frameImage[0], &sys->frameImage[1], &sys->frameImage[2],
                       &sys->topImage[0], &sys->topImage[1], &sys->topImage[2],
                       &sys->bottomImage[0], &sys->bottomImage[1], &sys->bottomImage[2],
                       sys->refBuf[0], sys->refBuf[1], sys->refBuf[2], width, height);
        _RefImageInit(&sys->frameImage[0], width, height);
        _RefImageInit(&sys->frameImage[1], width, height);
        _RefImageInit(&sys->frameImage[2], width, height);
        _RefImageInit(&sys->topImage[0], width, height >> 1);
        _RefImageInit(&sys->topImage[1], width, height >> 1);
        _RefImageInit(&sys->topImage[2], width, height >> 1);
        _RefImageInit(&sys->bottomImage[0], width, height >> 1);
        _RefImageInit(&sys->bottomImage[1], width, height >> 1);
        _RefImageInit(&sys->bottomImage[2], width, height >> 1);
    }
}

/* 0x00359358 (224 B) a frame and its top field share the buffer; the bottom field is its second half */
void _initRefImages(RefImage *f0, RefImage *f1, RefImage *f2, RefImage *t0, RefImage *t1, RefImage *t2,
                    RefImage *b0, RefImage *b1, RefImage *b2, MacroBlock *buf0, MacroBlock *buf1, MacroBlock *buf2, int width, int height)
{
    u_int half0, half1, half2;

    f0->addr = IMAGE_ADDR(buf0);
    f1->addr = IMAGE_ADDR(buf1);
    f2->addr = IMAGE_ADDR(buf2);
    t0->addr = IMAGE_ADDR(buf0);
    t1->addr = IMAGE_ADDR(buf1);
    t2->addr = IMAGE_ADDR(buf2);
    half0 = width * height / 512 * 384;
    half0 += (u_int)buf0;
    b0->addr = IMAGE_ADDR(half0);
    half1 = width * height / 512 * 384;
    half1 += (u_int)buf1;
    b1->addr = IMAGE_ADDR(half1);
    half2 = width * height / 512 * 384;
    half2 += (u_int)buf2;
    b2->addr = IMAGE_ADDR(half2);
}

/* 0x00359438 (224 B) loads a quantiser matrix from memory, with the stream's DMA set aside */
void _setDefaultQM(MpegSys *sys, u_int cmd, u_char *qm)
{
    CbData cb;
    int intr;

    cb.type = CB_STOPDMA;
    _dispatchMpegCallback(sys->mp, &cb);
    _waitIpuIdle(sys);
    HW_WRITE32(IPU_CMD, 0);
    _waitIpuIdle(sys);
    intr = DIntr();
    HW_WRITE32(D4_MADR, PHYS(qm));
    HW_WRITE32(D4_QWC, 4);
    HW_WRITE32(D4_CHCR, 0x101);
    if (intr)
        EIntr();
    _sendIpuCommand(sys, cmd);
    _waitIpuIdle(sys);
    cb.type = CB_RESTARTDMA;
    _dispatchMpegCallback(sys->mp, &cb);
}

/* 0x00359518 (304 B) sequence_extension() */
void _sequenceExtension(MpegSys *sys)
{
    u_int v, profile, bitRateExt, hExt, vExt, vbvExt;

    sys->isMpeg2 = 1;
    _ipuSetMPEG1(0);
    v = _nextBit(sys, 28);
    bitRateExt = (v >> 1) & 0xfff;
    vExt = (v >> 13) & 3;
    hExt = (v >> 15) & 3;
    sys->chromaFormat = (v >> 17) & 3;
    if (sys->chromaFormat != 1)
        _Error(sys, "_chroma_format needs to be 1: 420");
    sys->progressiveSeq = (v >> 19) & 1;
    profile = v >> 20;
    vbvExt = _nextBit(sys, 16) >> 8;
    if (profile != 0x48 && profile != 0x58 && profile != 0x44)
        _Error(sys, "Unsupported profile/level");
    sys->hsize = (hExt << 12) | (sys->hsize & 0xfff);
    sys->vsize = (vExt << 12) | (sys->vsize & 0xfff);
    sys->bitRate += bitRateExt << 18;
    sys->vbvSize += vbvExt << 10;
}

/* 0x00359648 (144 B) sequence_display_extension() */
void _sequenceDisplayExtension(MpegSys *sys)
{
    _nextBit(sys, 3);
    if (_nextBit(sys, 1)) {
        _nextBit(sys, 8);
        _nextBit(sys, 8);
        sys->matrixCoeff = _nextBit(sys, 8);
    }
    sys->displayWidth = _nextBit(sys, 14);
    _nextBit(sys, 1);
    sys->displayHeight = _nextBit(sys, 14);
}

/* 0x003596d8 (16 B) */
void _sequenceScalableExtension(MpegSys *sys)
{
    _Error(sys, "_sequenceScalableExtension() is not implemented");
}

/* 0x003596e8 (16 B) */
void _unknownExtension(MpegSys *sys)
{
    _Error(sys, "Unknown Extension");
}

/* 0x003596f8 (16 B) */
void _pictureSpatialScalableExtension(MpegSys *sys)
{
    _Error(sys, "_pictureSpatialScalableExtension is not supported");
}

/* 0x00359708 (16 B) */
void _pictureTemporalScalableExtension(MpegSys *sys)
{
    _Error(sys, "_pictureTemporalScalableExtension is not supported");
}

/* 0x00359718 (16 B) the callback CB_STOPDMA when the user sets none */
void _defStopDMA(sceMpeg *mp, void *cbdata, void *anyData)
{
    sceIpuStopDMA(&mp->sys->dmaEnv);
}

/* 0x00359728 (16 B) the callback CB_RESTARTDMA when the user sets none */
void _defRestartDMA(sceMpeg *mp, void *cbdata, void *anyData)
{
    sceIpuRestartDMA(&mp->sys->dmaEnv);
}

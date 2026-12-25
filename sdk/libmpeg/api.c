// cc: 2.9+2.96 -O2 -G0
/* libmpeg: the public interface and the control of the decoding of one sceMpeg */
#include "mpeg.h"
#include "../include/kernel.h"

extern void *memset(void *p, int c, u_int n);
extern int sprintf(char *s, const char *fmt, ...);
extern void _sendDataToIPU(MpegSys *sys, u_int addr, int size);
extern int _nextHeader(MpegSys *sys);
extern int _updateRefImage(MpegSys *sys, int second);
extern int _decPicture(MpegSys *sys);
extern void _outputFrame(MpegSys *sys, int frameNo, int nPending);
extern void _dispRefImage(MpegSys *sys, RefImage *image, int frameNo);
extern void _dispRefImageField(MpegSys *sys, RefImage *top, RefImage *bottom, int frameNo);
extern void _ipuSetMPEG1(int on);

void _Error(MpegSys *sys, char *msg);
void _Error1(MpegSys *sys, char *fmt, int arg);
void _clearOnce(MpegSys *sys);
void _clearEach(MpegSys *sys);
int _getpic(sceMpeg *mp);
int _decodeOrSkip(sceMpeg *mp, int n, int max);
int _decodeOrSkipFrame(sceMpeg *mp, int n, int max);
int _decodeOrSkipField(sceMpeg *mp, int n, int max);
int _sceMpegFlush(sceMpeg *mp);
void _resetSequence(MpegSys *sys);
void _lastFrame(MpegSys *sys);
int _dispatchMpegCallback(sceMpeg *mp, void *cbdata);
int _dispatchMpegCbNodata(sceMpeg *mp);
int sceMpegReset(sceMpeg *mp);
int sceMpegClearRefBuff(sceMpeg *mp);
void _workInit(WorkArea *w, u_int base, u_int size);
void _workMark(WorkArea *w);
void *_workAlloc(MpegSys *sys, WorkArea *w, u_int size, u_int align);
extern void _defStopDMA(sceMpeg *mp, void *cbdata, void *anyData); /* 0x00359718 */
extern void _defRestartDMA(sceMpeg *mp, void *cbdata, void *anyData); /* 0x00359728 */

/* 0x003580b8 (168 B) resets the IPU and its two DMA channels */
void sceMpegInit(void)
{
    int intr = DIntr();

    HW_WRITE32(D_ENABLEW, HW_READ32(D_ENABLER) | 0x10000);
    HW_WRITE32(D3_CHCR, HW_READ32(D3_CHCR) & ~0x100);
    HW_WRITE32(D4_CHCR, HW_READ32(D4_CHCR) & ~0x100);
    HW_WRITE32(D_ENABLEW, HW_READ32(D_ENABLER) & ~0x10000);
    if (intr)
        EIntr();
    HW_WRITE32(D3_QWC, 0);
    HW_WRITE32(D4_QWC, 0);
    sceIpuInit();
}

/* 0x00358160 (520 B) builds the private state in the user's work area */
int sceMpegCreate(sceMpeg *mp, u_char *work, int size)
{
    MpegSys *sys;
    u_int rest;

    memset(work, 0, size);
    sys = (MpegSys *)(((u_int)work + 3) / 4 * 4);
    rest = size - ((u_int)sys - (u_int)work);
    if (rest < sizeof(MpegSys)) {
        _Error(sys, "The size of work area is too small");
        return 0;
    }
    mp->sys = sys;
    _workInit(&sys->work, (u_int)(sys + 1), rest - sizeof(MpegSys));
    mp->width = 0;
    mp->height = 0;
    mp->frameCount = 0;
    mp->pts = -1;
    mp->dts = -1;
    mp->flags = 0;
    mp->pts2nd = -1;
    mp->dts2nd = -1;
    mp->flags2nd = 0;
    sys->out180[0] = 0;
    sys->out180[1] = 0;
    sys->out180[2] = 0;
    sys->out180[3] = 0;
    sys->out180[4] = 0;
    sys->out180[5] = 0;
    sys->outWidth = 0;
    sys->outHeight = 0;
    sys->firstField = 0;
    sys->image = 0;
    sys->imageWidth = 0;
    sys->imageHeight = 0;
    sys->imageSize = 0;
    sys->usePrevRef = 0;
    sys->newPts = -1;
    sys->newPtsState = 0;
    sys->cb[CB_ERROR].func = 0;
    sys->cb[CB_NODATA].func = 0;
    sys->cb[CB_STOPDMA].func = (MpegCallback)_defStopDMA;
    sys->cb[CB_RESTARTDMA].func = (MpegCallback)_defRestartDMA;
    sys->cb[CB_BACKGROUND].func = 0;
    sys->cb[CB_TIMESTAMP].func = 0;
    sys->cb[CB_STR].func = 0;
    sys->strCb = _workAlloc(sys, &sys->work, 64 * sizeof(StrCallback), 8);
    sys->nStrCb = 0;
    sys->refBuf[0] = 0;
    sys->refBuf[1] = 0;
    sys->refBuf[2] = 0;
    sys->ptsEnabled = 0;
    sys->ptsStep = 0;
    sys->lastPts = -1;
    sys->ptsFields = 0;
    sys->ptsOdd = 0;
    sys->firstFrame = 0;
    sys->convert = 1;
    sys->maxI = -1;
    sys->maxP = -1;
    sys->maxB = -1;
    sys->mp = mp;
    _clearOnce(sys);
    sceMpegReset(mp);
    sceMpegClearRefBuff(mp);
    sys->frame[0] = &sys->frameImage[0];
    sys->frame[1] = &sys->frameImage[1];
    sys->frame[3] = &sys->frameImage[2];
    sys->top[0] = &sys->topImage[0];
    sys->top[1] = &sys->topImage[1];
    sys->top[3] = &sys->topImage[2];
    sys->bottom[0] = &sys->bottomImage[0];
    sys->bottom[1] = &sys->bottomImage[1];
    sys->bottom[3] = &sys->bottomImage[2];
    _workMark(&sys->work);
    sys->lastTemporalRef = -1;
    sys->gopStart = 0;
    sys->gopBase = 0;
    sys->prediction = 0x70003600;
    /* the result is not set on success */
}

/* 0x00358368 (8 B) */
int sceMpegDelete(sceMpeg *mp)
{
    return 1;
}

/* 0x00358370 (40 B) feeds the IPU with a piece of the elementary stream */
void sceMpegAddBs(sceMpeg *mp, u_int addr, int size)
{
    _sendDataToIPU(mp->sys, addr, (size + 19) / 16 * 16);
}

/* 0x00358398 (72 B) decodes a picture and converts it to RGB32 */
int sceMpegGetPicture(sceMpeg *mp, u_int image, int size)
{
    MpegSys *sys = mp->sys;

    sys->convert = 1;
    sys->image = PHYS(image) | 0x20000000;
    sys->imageSize = size;
    sys->imageHeight = 0;
    sys->imageWidth = 0;
    return _getpic(mp);
}

/* 0x003583e0 (72 B) decodes a picture and leaves it in YCbCr */
int sceMpegGetPictureRAW8(sceMpeg *mp, u_int image, int size)
{
    MpegSys *sys = mp->sys;

    sys->convert = 0;
    sys->image = PHYS(image) | 0x20000000;
    sys->imageSize = size;
    sys->imageHeight = 0;
    sys->imageWidth = 0;
    return _getpic(mp);
}

/* 0x00358428 (80 B) the same with the size of the buffer in macroblocks */
int sceMpegGetPictureRAW8xy(sceMpeg *mp, u_int image, int mbx, int mby)
{
    MpegSys *sys = mp->sys;

    sys->convert = 0;
    sys->image = PHYS(image) | 0x20000000;
    sys->imageSize = mbx * mby;
    sys->imageWidth = mbx << 4;
    sys->imageHeight = mby << 4;
    return _getpic(mp);
}

/* 0x00358478 (24 B) how many I, P and B pictures to decode before skipping (-1 all) */
void sceMpegSetDecodeMode(sceMpeg *mp, int maxI, int maxP, int maxB)
{
    MpegSys *sys = mp->sys;

    sys->maxI = maxI;
    sys->maxP = maxP;
    sys->maxB = maxB;
}

/* 0x00358490 (32 B) */
void sceMpegGetDecodeMode(sceMpeg *mp, int *maxI, int *maxP, int *maxB)
{
    MpegSys *sys = mp->sys;

    *maxI = sys->maxI;
    *maxP = sys->maxP;
    *maxB = sys->maxB;
}

/* 0x003584b0 (16 B) */
int sceMpegIsEnd(sceMpeg *mp)
{
    return mp->sys->eos;
}

/* 0x003584c0 (16 B) */
int sceMpegIsRefBuffEmpty(sceMpeg *mp)
{
    return mp->sys->nPending == 0;
}

/* 0x003584d0 (80 B) */
int sceMpegReset(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    sys->eos = 0;
    sys->nPending = 0;
    sys->started = 0;
    mp->frameCount = 0;
    sys->firstFrame = 0;
    sys->lastPts = -1;
    _clearEach(sys);
    sys->frameNo = 0;
    _resetSequence(sys);
}

/* 0x00358520 (88 B) forgets the reference images */
int sceMpegClearRefBuff(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    if (sys->frame[0]) sys->frame[0]->valid = 0;
    if (sys->top[0]) sys->top[0]->valid = 0;
    if (sys->bottom[0]) sys->bottom[0]->valid = 0;
    if (sys->frame[1]) sys->frame[1]->valid = 0;
    if (sys->top[1]) sys->top[1]->valid = 0;
    if (sys->bottom[1]) sys->bottom[1]->valid = 0;
    return 1;
}

/* 0x00358578 (40 B) returns the previous callback */
MpegCallback sceMpegAddCallback(sceMpeg *mp, int type, MpegCallback func, void *data)
{
    MpegSys *sys = mp->sys;
    MpegCallback old = sys->cb[type].func;

    sys->cb[type].func = func;
    sys->cb[type].data = data;
    return old;
}

/* 0x003585a0 (80 B) calls the callback of the type which cbdata has */
int _dispatchMpegCallback(sceMpeg *mp, void *cbdata)
{
    int ret = 0;

    if (mp) {
        MpegSys *sys = mp->sys;
        if (sys) {
            int type = *(int *)cbdata;
            if (sys->cb[type].func)
                ret = sys->cb[type].func(mp, cbdata, sys->cb[type].data);
        }
    }
    return ret;
}

/* 0x003585f0 (40 B) the decoder waits for data */
int _dispatchMpegCbNodata(sceMpeg *mp)
{
    CbData cb;

    cb.type = CB_NODATA;
    return _dispatchMpegCallback(mp, &cb);
}

/* 0x00358618 (20 B) time stamps are computed from now on, one step per field */
void _setPtsStep(sceMpeg *mp, s64 step)
{
    MpegSys *sys = mp->sys;

    sys->ptsEnabled = 1;
    sys->ptsStep = step;
}

/* 0x00358630 (16 B) */
void _clearPtsStep(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;

    sys->ptsEnabled = 0;
    sys->ptsStep = 0;
}

/* 0x00358640 (12 B) */
void _setImage(sceMpeg *mp, u_int image)
{
    mp->sys->image = image;
}

/* 0x00358650 (12 B) */
int _getOutWidth(sceMpeg *mp)
{
    return mp->sys->outWidth;
}

/* 0x00358660 (12 B) */
int _getOutHeight(sceMpeg *mp)
{
    return mp->sys->outHeight;
}

/* 0x00358670 (12 B) */
int *_getOutOffsetX(sceMpeg *mp)
{
    return mp->sys->out180;
}

/* 0x00358680 (12 B) */
int *_getOutOffsetY(sceMpeg *mp)
{
    return mp->sys->out180;
}

/* 0x00358690 (16 B) returns the previous value */
int _setUsePrevRef(sceMpeg *mp, int on)
{
    MpegSys *sys = mp->sys;
    int old = sys->usePrevRef;

    sys->usePrevRef = on;
    return old;
}

/* 0x003586a0 (20 B) the time stamp of the next picture */
void _setNextPts(sceMpeg *mp, s64 pts)
{
    MpegSys *sys = mp->sys;

    sys->newPts = pts;
    sys->newPtsState = 1;
}

/* 0x003586b8 (24 B) */
void _workInit(WorkArea *w, u_int base, u_int size)
{
    w->base = base;
    w->size = size;
    w->current = base;
    w->mark = base;
}

/* 0x003586d0 (16 B) */
void _workMark(WorkArea *w)
{
    w->mark = w->current;
}

/* 0x003586e0 (16 B) frees what was allocated after the mark */
void _workRelease(WorkArea *w)
{
    w->current = w->mark;
}

/* 0x003586f0 (112 B) */
void *_workAlloc(MpegSys *sys, WorkArea *w, u_int size, u_int align)
{
    u_int p = (w->current + align - 1) / align * align;

    if (w->base + w->size >= p + size) {
        w->current = p + size;
    } else {
        _Error(sys, "work area size is too small");
        p = 0;
    }
    return (void *)p;
}

/* 0x00358760 (24 B) */
u_int _workFree(WorkArea *w)
{
    return w->base + w->size - w->current;
}

/* 0x00358778 (368 B) decodes until an image is output */
int _getpic(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;
    int type = 1;
    int ret = 0;

    sys->eos = 0;
    if (sys->image & 0x3f) {
        _Error1(sys, "image buffer needs to be aligned to 64byte boundary(0x%08x)", sys->image);
        return -1;
    }
    sys->done = 0;
    do {
        if (ret != -1) {
            do {
                type = _nextHeader(sys);
            } while (type && sys->structure != sys->firstField && sys->isMpeg2);
        }
        switch (type) {
        case 0:
            _sceMpegFlush(mp);
            sys->eos = 1;
            break;
        case 1:
            sys->nI = sys->nP = sys->nB = 0;
            ret = _decodeOrSkip(mp, sys->nI, sys->maxI);
            sys->nI++;
            break;
        case 2:
            ret = _decodeOrSkip(mp, sys->nP, sys->maxP);
            sys->nP++;
            break;
        case 3:
        case 4:
            ret = _decodeOrSkip(mp, sys->nB, sys->maxB);
            sys->nB++;
            break;
        }
        if (sys->done)
            return 1;
    } while (!sys->eos);
    return 1;
}

/* 0x003588e8 (280 B) a frame picture */
int _decodeOrSkipFrame(sceMpeg *mp, int n, int max)
{
    MpegSys *sys = mp->sys;
    int skipped = 0;
    int ret, ok, ready;

    if (max == -1 || n < max) {
        if (!sys->started) {
            mp->frameCount = 0;
            sys->started = 1;
        }
        ready = _updateRefImage(sys, 0);
        ok = 0;
        if (ready)
            ok = _decPicture(sys) != 0;
        ret = ok;
    } else {
        ret = _updateRefImage(sys, 0);
        skipped = 1;
        _dispatchMpegCbNodata(mp);
    }
    _outputFrame(sys, sys->frameNo, sys->nPending);
    if (sys->structure != 3 && !skipped)
        sys->secondField = !sys->secondField;
    mp->frameCount = sys->frameNo - sys->firstFrame;
    if (!sys->secondField) {
        sys->frameNo++;
        sys->nPending++;
    }
    return ret;
}

/* 0x00358a00 (72 B) */
int _decodeOrSkip(sceMpeg *mp, int n, int max)
{
    if (mp->sys->structure != 3)
        return _decodeOrSkipField(mp, n, max);
    else
        return _decodeOrSkipFrame(mp, n, max);
}

/* 0x00358a48 (352 B) a pair of field pictures */
int _decodeOrSkipField(sceMpeg *mp, int n, int max)
{
    MpegSys *sys = mp->sys;
    int decode = 0;
    int ret, other, ok;

    sys->secondField = 0;
    if (max == -1 || n < max)
        decode = 1;
    if (!sys->started) {
        mp->frameCount = 0;
        sys->started = 1;
    }
    if (_updateRefImage(sys, 0) && decode)
        _decPicture(sys);
    sys->secondField = 1;
    if (!_nextHeader(sys)) {
        _sceMpegFlush(mp);
        sys->eos = 1;
        return 0;
    }
    other = 2;
    if (sys->firstField != 1)
        other = 1;
    if (sys->structure != other)
        return -1;
    ret = 0;
    ok = 0;
    if (_updateRefImage(sys, 1))
        ok = 1;
    if (ok && decode && _decPicture(sys))
        ret = 1;
    _outputFrame(sys, sys->frameNo, sys->nPending);
    sys->secondField = 0;
    mp->frameCount = sys->frameNo - sys->firstFrame;
    sys->frameNo++;
    sys->nPending++;
    if (!decode)
        _dispatchMpegCbNodata(mp);
    return ret;
}

/* 0x00358ba8 (104 B) shows the last reference image */
int _sceMpegFlush(sceMpeg *mp)
{
    MpegSys *sys = mp->sys;
    int ret = 0;

    if (sys->nPending && sys->started) {
        _lastFrame(sys);
        mp->frameCount = sys->frameNo - sys->firstFrame;
        sys->nPending = 0;
        ret = 1;
    }
    return ret;
}

/* 0x00358c10 (16 B) MPEG-1 until a sequence extension comes */
void _resetSequence(MpegSys *sys)
{
    sys->isMpeg2 = 0;
    _ipuSetMPEG1(1);
}

/* 0x00358c20 (128 B) */
void _lastFrame(MpegSys *sys)
{
    int n = sys->frameNo;

    if (sys->secondField) {
        _Error(sys, "the second field is missing");
    } else if (sys->structure == 3) {
        _dispRefImage(sys, sys->frame[1], n - 1);
    } else {
        _dispRefImageField(sys, sys->top[1], sys->bottom[1], n - 1);
    }
    sys->secondField = 0;
}

/* 0x00358ca0 (96 B) */
void _clearOnce(MpegSys *sys)
{
    u_int spr = 0x70000000;

    _ipuSetMPEG1(1);
    sys->mc[0].spr = spr;
    sys->mc[0].residual = spr + 0x1800;
    sys->mc[1].spr = spr + 0x1b00;
    sys->mc[1].residual = spr + 0x3300;
    sys->sprIndex = 0;
}

/* 0x00358d00 (200 B) stops the DMA channels and resets the IPU */
void _clearEach(MpegSys *sys)
{
    int intr;

    sys->bitsDirty = 1;
    sys->dcReset = 0;
    intr = DIntr();
    HW_WRITE32(D_ENABLEW, HW_READ32(D_ENABLER) | 0x10000);
    HW_WRITE32(D3_CHCR, 0);
    HW_WRITE32(D4_CHCR, 0);
    HW_WRITE32(D9_CHCR, 0);
    HW_WRITE32(D_ENABLEW, HW_READ32(D_ENABLER) & ~0x10000);
    if (intr)
        EIntr();
    HW_WRITE32(D3_QWC, 0);
    HW_WRITE32(D4_QWC, 0);
    HW_WRITE32(D9_QWC, 0);
    HW_WRITE32(IPU_CTRL, 0x40000000);
    sceIpuSync(0, 0);
}

/* 0x00358dc8 (16 B) */
void _printError(char *msg)
{
    scePrintf("[MPEG ERROR]%s\n", msg);
}

/* 0x00358dd8 (56 B) an error with a number in its text */
void _Error1(MpegSys *sys, char *fmt, int arg)
{
    char msg[256];

    sprintf(msg, fmt, arg);
    _Error(sys, msg);
}

/* 0x00358e10 (88 B) gives the message to the user's callback, or prints it */
void _Error(MpegSys *sys, char *msg)
{
    if (sys->mp && sys && sys->cb[CB_ERROR].func) {
        CbError cb;
        cb.type = CB_ERROR;
        cb.message = msg;
        _dispatchMpegCallback(sys->mp, &cb);
    } else {
        _printError(msg);
    }
}

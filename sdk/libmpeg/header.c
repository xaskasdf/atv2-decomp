// cc: 2.9+2.96 -O2 -G0
/* libmpeg: the headers of pictures and groups, their extensions, and the bookkeeping of the reference images */
#include "mpeg.h"

extern int sprintf(char *s, const char *fmt, ...);
extern u_int _nextBit(MpegSys *sys, int n);
extern u_int _peepBit(MpegSys *sys, int n);
extern void _flushBuf(MpegSys *sys, int n);
extern void _nextStartCode(MpegSys *sys);
extern void _waitIpuIdle(MpegSys *sys);
extern void _sendIpuCommand(MpegSys *sys, u_int cmd);
extern int _pictureData0(MpegSys *sys);
extern int _dispatchMpegCallback(sceMpeg *mp, void *cbdata);
extern void _Error(MpegSys *sys, char *msg);
extern void _sequenceHeader(MpegSys *sys);
extern void _sequenceExtension(MpegSys *sys);
extern void _sequenceDisplayExtension(MpegSys *sys);
extern void _sequenceScalableExtension(MpegSys *sys); /* 0x003596d8 */
extern void _unknownExtension(MpegSys *sys); /* 0x003596e8 */
extern void _pictureSpatialScalableExtension(MpegSys *sys); /* 0x003596f8 */
extern void _pictureTemporalScalableExtension(MpegSys *sys); /* 0x00359708 */
extern void _dispRefImage(MpegSys *sys, RefImage *image, int frameNo);
extern void _dispRefImageField(MpegSys *sys, RefImage *top, RefImage *bottom, int frameNo);

void _extrainfo(MpegSys *sys);
void _extensionAndUserData(MpegSys *sys);
void _pictureHeader(MpegSys *sys);
void _pictureCodingExtension(MpegSys *sys);
void _groupOfPicturesHeader(MpegSys *sys);
void _quantMatrixExtension(MpegSys *sys);
void _pictureDisplayExtension(MpegSys *sys);
void _copyrightExtension(MpegSys *sys);
void _updateTempTackData(MpegSys *sys, int temporalRef);

/* 0x003551d8 (128 B) */
void _nextStartCode(MpegSys *sys)
{
    int n;

    _waitIpuIdle(sys);
    n = -(HW_READ32(IPU_BP) & 7) & 7;
    if (n)
        _flushBuf(sys, n);
    while (_peepBit(sys, 24) != 1)
        _flushBuf(sys, 8);
}

/* 0x00355258 (104 B) the rest of a slice header */
int _sliceB(MpegSys *sys)
{
    sys->quantiserScale = _nextBit(sys, 5);
    if (_nextBit(sys, 1)) {
        _nextBit(sys, 1);
        _flushBuf(sys, 7);
        _extrainfo(sys);
    }
    return 0;
}

/* 0x003552c0 (272 B) reads headers up to a picture; returns its type, 0 at the end of the sequence */
int _nextHeader(MpegSys *sys)
{
    CbTimeStamp ts;

    while (1) {
        _nextStartCode(sys);
        switch (_nextBit(sys, 32)) {
        case 0x1b3:
            _sequenceHeader(sys);
            break;
        case 0x1b7:
            return 0;
        case 0x1b8:
            _groupOfPicturesHeader(sys);
            break;
        case 0x100:
            _pictureHeader(sys);
            ts.type = CB_TIMESTAMP;
            ts.pts = -1;
            ts.dts = -1;
            _dispatchMpegCallback(sys->mp, &ts);
            sys->pts = ts.pts;
            sys->dts = ts.dts;
            return sys->codingType;
        }
    }
}

/* 0x003553d0 (200 B) picture_header() */
void _pictureHeader(MpegSys *sys)
{
    int temporalRef = _nextBit(sys, 10);

    sys->codingType = _nextBit(sys, 3);
    _nextBit(sys, 16);
    if (sys->codingType == 2 || sys->codingType == 3) {
        sys->fullPelForward = _nextBit(sys, 1);
        sys->forwardFCode = _nextBit(sys, 3);
    }
    if (sys->codingType == 3) {
        sys->fullPelBackward = _nextBit(sys, 1);
        sys->backwardFCode = _nextBit(sys, 3);
    }
    _extrainfo(sys);
    _extensionAndUserData(sys);
    _updateTempTackData(sys, temporalRef);
}

/* 0x00355498 (296 B) runs the extensions and skips the user data after a header */
void _extensionAndUserData(MpegSys *sys)
{
    void (*parse[11])(MpegSys *) = {
        _unknownExtension, _sequenceExtension, _sequenceDisplayExtension, _quantMatrixExtension,
        _copyrightExtension, _sequenceScalableExtension, _unknownExtension, _pictureDisplayExtension,
        _pictureCodingExtension, _pictureSpatialScalableExtension, _pictureTemporalScalableExtension
    };
    u_int code;

    _nextStartCode(sys);
    while ((code = _peepBit(sys, 32)) == 0x1b5 || code == 0x1b2) {
        if (code == 0x1b5) {
            u_int id;
            _flushBuf(sys, 32);
            id = _nextBit(sys, 4);
            id = id > 10 ? 0 : id;
            parse[id](sys);
            _nextStartCode(sys);
        } else {
            _flushBuf(sys, 32);
            _nextStartCode(sys);
        }
    }
}

/* 0x003555c0 (496 B) picture_coding_extension() */
void _pictureCodingExtension(MpegSys *sys)
{
    sys->fCode[0][0] = _nextBit(sys, 4);
    sys->fCode[0][1] = _nextBit(sys, 4);
    sys->fCode[1][0] = _nextBit(sys, 4);
    sys->fCode[1][1] = _nextBit(sys, 4);
    HW_WRITE32(IPU_CTRL, (HW_READ32(IPU_CTRL) & ~0x00030000) | (_nextBit(sys, 2) << 16));     /* intra DC precision */
    sys->structure = _nextBit(sys, 2);
    if (!sys->firstField)
        sys->firstField = sys->structure;
    sys->topFieldFirst = _nextBit(sys, 1);
    sys->framePredFrameDct = _nextBit(sys, 1);
    sys->concealmentMv = _nextBit(sys, 1);
    HW_WRITE32(IPU_CTRL, (HW_READ32(IPU_CTRL) & ~0x00400000) | (_nextBit(sys, 1) << 22));     /* q scale type */
    HW_WRITE32(IPU_CTRL, (HW_READ32(IPU_CTRL) & ~0x00200000) | (_nextBit(sys, 1) << 21));     /* intra VLC format */
    HW_WRITE32(IPU_CTRL, (HW_READ32(IPU_CTRL) & ~0x00100000) | (_nextBit(sys, 1) << 20));     /* alternate scan */
    sys->repeatFirstField = _nextBit(sys, 1);
    _nextBit(sys, 1);
    sys->progressiveFrame = _nextBit(sys, 1);
    if (_nextBit(sys, 1)) {
        _nextBit(sys, 1);
        _nextBit(sys, 3);
        _nextBit(sys, 1);
        _nextBit(sys, 7);
        _nextBit(sys, 8);
    }
}

/* 0x003557b0 (72 B) skips the extra information of a picture or slice */
void _extrainfo(MpegSys *sys)
{
    while (_nextBit(sys, 1))
        _flushBuf(sys, 8);
}

/* 0x003557f8 (120 B) the display order of the picture since the start of the stream */
void _updateTempTackData(MpegSys *sys, int temporalRef)
{
    int wrapped = 0;
    int last = 0;

    if (sys->codingType != 3 && temporalRef) {
        if (temporalRef < last)
            wrapped = !sys->gopStart;
        sys->gopStart = 0;
        last = temporalRef;
    }
    sys->temporalRef = sys->gopBase + temporalRef;
    if (wrapped && temporalRef <= last)
        sys->temporalRef += 1024;
    sys->lastTemporalRef = sys->lastTemporalRef < sys->temporalRef ? sys->temporalRef : sys->lastTemporalRef;
}

/* 0x00355870 (160 B) group_of_pictures_header() */
void _groupOfPicturesHeader(MpegSys *sys)
{
    sys->usePrevRef = 0;
    sys->gopStart = 1;
    sys->gopBase = sys->lastTemporalRef + 1;
    _nextBit(sys, 1);
    _nextBit(sys, 5);
    _nextBit(sys, 6);
    _nextBit(sys, 1);
    _nextBit(sys, 6);
    _nextBit(sys, 6);
    sys->closedGop = _nextBit(sys, 1);
    sys->brokenLink = _nextBit(sys, 1);
    _extensionAndUserData(sys);
}

/* 0x00355910 (200 B) quant_matrix_extension() */
void _quantMatrixExtension(MpegSys *sys)
{
    if ((sys->loadIntraQM = _nextBit(sys, 1))) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, 0x50000000);
        _waitIpuIdle(sys);
    }
    if ((sys->loadNonIntraQM = _nextBit(sys, 1))) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, 0x58000000);
        _waitIpuIdle(sys);
    }
    if (_nextBit(sys, 1))
        _Error(sys, "load_chroma_intra_quantizer_matrix == 1");
    if (_nextBit(sys, 1))
        _Error(sys, "load_chroma_non_intra_quantizer_matrix == 1");
}

/* 0x003559d8 (248 B) picture_display_extension() */
void _pictureDisplayExtension(MpegSys *sys)
{
    int i, n;

    if (sys->progressiveSeq) {
        if (sys->repeatFirstField)
            n = sys->topFieldFirst ? 3 : 2;
        else
            n = 1;
    } else {
        if (sys->structure != 3)
            n = 1;
        else
            n = sys->repeatFirstField ? 3 : 2;
    }
    for (i = 0; i < n; i++) {
        sys->centerH[i] = _nextBit(sys, 16);
        _nextBit(sys, 1);
        sys->centerV[i] = _nextBit(sys, 16);
        _nextBit(sys, 1);
    }
}

/* 0x00355ad0 (144 B) copyright_extension(), skipped */
void _copyrightExtension(MpegSys *sys)
{
    _nextBit(sys, 1);
    _nextBit(sys, 8);
    _nextBit(sys, 1);
    _nextBit(sys, 7);
    _nextBit(sys, 1);
    _nextBit(sys, 20);
    _nextBit(sys, 1);
    _nextBit(sys, 22);
    _nextBit(sys, 1);
    _nextBit(sys, 22);
}

/* 0x00355b60 (208 B) decodes the picture data into the current image */
int _decPicture(MpegSys *sys)
{
    RefImage *image;
    int ret;

    if (sys->structure == 3 && sys->secondField) {
        _Error(sys, "odd number of field pictures");
        sys->secondField = 0;
    }
    switch (sys->structure) {
    case 3:
        image = sys->frame[2];
        break;
    case 1:
        image = sys->top[2];
        break;
    case 2:
        image = sys->bottom[2];
        break;
    default:
        image = sys->frame[2];
        _Error(sys, "unknown picture sutructure");
        break;
    }
    ret = _pictureData0(sys);
    if (ret)
        image->valid = 1;
    return ret;
}

/* 0x00355c30 (144 B) shows a B picture at once, or the previous reference */
void _outputFrame(MpegSys *sys, int frameNo, int nPending)
{
    if (nPending) {
        if (sys->structure == 3) {
            RefImage *image;
            if (sys->codingType == 3)
                image = sys->frame[3];
            else
                image = sys->frame[0];
            _dispRefImage(sys, image, frameNo - 1);
        } else {
            RefImage *top, *bottom;
            if (sys->codingType == 3) {
                top = sys->top[3];
                bottom = sys->bottom[3];
            } else {
                top = sys->top[0];
                bottom = sys->bottom[0];
            }
            _dispRefImageField(sys, top, bottom, frameNo - 1);
        }
    }
    if (sys->newPtsState == 1)
        sys->newPtsState = 2;
}

/* 0x00355cc0 (696 B) chooses the image to decode into; returns whether the references it needs are there */
int _updateRefImage(MpegSys *sys, int second)
{
    int ret;
    RefImage *image;
    int needed;

    image = 0;
    ret = 0;
    needed = 4;
    if (sys->structure == 3)
        needed = 2;
    if (sys->codingType == 3) {
        sys->frame[2] = sys->frame[3];
        sys->top[2] = sys->top[3];
        sys->bottom[2] = sys->bottom[3];
        if (sys->nI + sys->nP >= needed) {
            sys->usePrevRef = 0;
            sys->brokenLink = 0;
            sys->closedGop = 0;
        }
        if ((sys->usePrevRef || sys->brokenLink) && !sys->closedGop) {
            sys->frame[0]->valid = 0;
            sys->top[0]->valid = 0;
            sys->bottom[0]->valid = 0;
        }
        sys->usePrevRef = 0;
        sys->brokenLink = 0;
        if (sys->structure == 3) {
            if (sys->frame[0]->valid == 1 || sys->closedGop) {
                if (sys->frame[1]->valid == 1)
                    ret = 1;
            }
        } else {
            if ((sys->top[0]->valid == 1 && sys->bottom[0]->valid == 1) || sys->closedGop) {
                if (sys->top[1]->valid == 1 && sys->bottom[1]->valid == 1)
                    ret = 1;
            }
        }
    } else {
        if (!second) {
            RefImage *t;
            t = sys->frame[0]; sys->frame[0] = sys->frame[1]; sys->frame[1] = t;
            t = sys->top[0]; sys->top[0] = sys->top[1]; sys->top[1] = t;
            t = sys->bottom[0]; sys->bottom[0] = sys->bottom[1]; sys->bottom[1] = t;
        }
        sys->frame[2] = sys->frame[1];
        sys->top[2] = sys->top[1];
        sys->bottom[2] = sys->bottom[1];
        if (sys->structure == 3) {
            if (sys->codingType != 2 || sys->frame[0]->valid == 1)
                ret = 1;
        } else {
            RefImage *other = sys->structure == 1 ? sys->bottom[2] : sys->top[2];
            if (sys->codingType != 2 || (second && other->valid == 1)
                || (sys->top[0]->valid == 1 && sys->bottom[0]->valid == 1))
                ret = 1;
        }
    }
    switch (sys->structure) {
    case 3: image = sys->frame[2]; break;
    case 1: image = sys->top[2]; break;
    case 2: image = sys->bottom[2]; break;
    }
    image->valid = 0;
    image->pts = sys->pts;
    image->dts = sys->dts;
    image->codingType = sys->codingType;
    image->structure = sys->structure;
    image->progressiveSeq = sys->progressiveSeq;
    image->progressiveFrame = sys->progressiveFrame;
    image->topFieldFirst = sys->topFieldFirst;
    image->repeatFirstField = sys->repeatFirstField;
    image->centerH[0] = sys->centerH[0];
    image->centerH[1] = sys->centerH[1];
    image->centerH[2] = sys->centerH[2];
    image->centerV[0] = sys->centerV[0];
    image->centerV[1] = sys->centerV[1];
    image->centerV[2] = sys->centerV[2];
    image->displayWidth = sys->displayWidth;
    image->displayHeight = sys->displayHeight;
    return ret;
}

/* 0x00355f78 (160 B) */
int _isOutSizeOK(MpegSys *sys, RefImage *image)
{
    char msg[256];
    int ok;

    if (sys->imageHeight)
        ok = sys->imageWidth >= image->width && sys->imageHeight >= image->height;
    else
        ok = sys->imageSize >= image->mbWidth * image->mbHeight;
    if (!ok) {
        sprintf(msg, "Too small buffer size for %dx%d picture\n", image->width, image->height);
        _Error(sys, msg);
    }
    return ok;
}

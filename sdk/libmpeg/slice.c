// cc: 2.9+2.96 -O2 -G0
/* libmpeg: slices, macroblocks and motion vectors, and the bit reader over the IPU */
#include "mpeg.h"
#include "../include/kernel.h"

extern int _dispatchMpegCallback(sceMpeg *mp, void *cbdata);
extern int _dispatchMpegCbNodata(sceMpeg *mp);
extern void _Error(MpegSys *sys, char *msg);
extern void _Error1(MpegSys *sys, char *msg, int value);
extern int _sliceB(MpegSys *sys);
extern int _motionComp0(MpegSys *sys, int address, int increment, int mbType, int motionType, int mv[2][2][2],
                        int select[2][2], int *dmv);
extern void _doMC(MpegSys *sys, int index);
extern void receiveDataFromIPU(u_int addr, int size);
extern int s_ipuTakesBits[16]; /* 0x004108b0 */

#define IPU_BUSY    0x80000000
#define IPU_ERROR   0x4000

#define MB_INTRA    1
#define MB_PATTERN  2
#define MB_BACKWARD 4
#define MB_FORWARD  8
#define MB_QUANT    0x10

enum { VDEC_INCREMENT, VDEC_TYPE, VDEC_MOTION, VDEC_DMVECTOR };

void _ipuSetMPEG1(int on);
int _waitBdecOut(MpegSys *sys);
int _getDmVector(MpegSys *sys);
void _dualPrimeVector(MpegSys *sys, int out[2][2], int *dmv, int x, int y);
int _mbAddressIncrement(MpegSys *sys);
int _sliceA0(MpegSys *sys, int nmb, int *address, int *increment, int mv[2][2][2]);
int _slice0(MpegSys *sys, int nmb);
int _skipMB0(MpegSys *sys, int mv[2][2][2], int *motionType, int select[2][2], int *mbType);
int _decMB0(MpegSys *sys, int *mbType, int *motionType, int *dctType, int mv[2][2][2], int select[2][2], int *dmv);
void _addMotionCode(int *pred, int rSize, int code, int residual, int fullPel);
void _motionVectors(MpegSys *sys, int mv[2][2][2], int *dmv, int select[2][2], int s, int count, int isField,
                    int hSize, int vSize, int hasDmv, int half);
void _motionVector(MpegSys *sys, int *mv, int *dmv, int hSize, int vSize, int hasDmv, int half, int fullPel);
void _sendIpuCommand(MpegSys *sys, u_int cmd);
void _waitIpuIdle(MpegSys *sys);
s64 _waitIpuIdle64(MpegSys *sys);
int _ipuVdec(MpegSys *sys, int table);
u_int _peepBit(MpegSys *sys, int n);
void _flushBuf(MpegSys *sys, int n);
u_int _nextBit(MpegSys *sys, int n);
extern void _nextStartCode(MpegSys *sys); /* 0x003551d8 */

/* 0x003539a8 (40 B) */
void _ipuSetMPEG1(int on)
{
    HW_WRITE32(IPU_CTRL, (HW_READ32(IPU_CTRL) & 0xff7fffff) | (on << 23));
}

/* 0x003539d0 (512 B) waits for the coefficients of a macroblock; 0 when the IPU found an error in them */
int _waitBdecOut(MpegSys *sys)
{
    int ok = 1;
    CbData cb, cb2;
    s64 top;
    u_int bp;

    _waitIpuIdle(sys);
    while (HW_READ32(D3_QWC) && !(HW_READ32(IPU_CTRL) & IPU_ERROR)) {
        if (!HW_READ32(D4_QWC) && !(HW_READ32(D4_CHCR) & 0x100)) {
            cb.type = CB_NODATA;
            _dispatchMpegCallback(sys->mp, &cb);
        }
    }
    bp = HW_READ32(IPU_BP);
    top = (s64)IPU_READ_TOP();
    sys->bitBuf = (int)top;
    if (top < 0)
        sys->nBit = (bp & 0x1f) ? 32 - (bp & 0x1f) : 0;
    else
        sys->nBit = 32;
    if (HW_READ32(IPU_CTRL) & IPU_ERROR) {
        int intr;

        _Error(sys, "Error code detected(BDEC)");
        cb2.type = CB_STOPDMA;
        _dispatchMpegCallback(sys->mp, &cb2);
        HW_WRITE32(IPU_CTRL, 0x40000000);
        cb2.type = CB_RESTARTDMA;
        _dispatchMpegCallback(sys->mp, &cb2);
        intr = DIntr();
        HW_WRITE32(D_ENABLEW, HW_READ32(D_ENABLER) | 0x10000);
        HW_WRITE32(D3_CHCR, 0);
        HW_WRITE32(D_ENABLEW, HW_READ32(D_ENABLER) & ~0x10000);
        if (intr)
            EIntr();
        ok = 0;
        HW_WRITE32(D3_QWC, 0);
    }
    return ok;
}

/* 0x00353bd0 (32 B) */
int _getDmVector(MpegSys *sys)
{
    return _ipuVdec(sys, VDEC_DMVECTOR);
}

/* 0x00353bf0 (392 B) the vectors of the opposite parity in a dual prime macroblock */
void _dualPrimeVector(MpegSys *sys, int out[2][2], int *dmv, int x, int y)
{
    if (sys->structure == 3) {
        if (sys->topFieldFirst) {
            out[0][0] = ((x + (x > 0)) >> 1) + dmv[0];
            out[0][1] = ((y + (y > 0)) >> 1) + dmv[1] - 1;
            out[1][0] = ((3 * x + (x > 0)) >> 1) + dmv[0];
            out[1][1] = ((3 * y + (y > 0)) >> 1) + dmv[1] + 1;
        } else {
            out[0][0] = ((3 * x + (x > 0)) >> 1) + dmv[0];
            out[0][1] = ((3 * y + (y > 0)) >> 1) + dmv[1] - 1;
            out[1][0] = ((x + (x > 0)) >> 1) + dmv[0];
            out[1][1] = ((y + (y > 0)) >> 1) + dmv[1] + 1;
        }
    } else {
        out[0][0] = ((x + (x > 0)) >> 1) + dmv[0];
        out[0][1] = ((y + (y > 0)) >> 1) + dmv[1];
        if (sys->structure == 1)
            out[0][1]--;
        else
            out[0][1]++;
    }
}

/* 0x00353d78 (272 B) */
int _mbAddressIncrement(MpegSys *sys)
{
    int total = 0;
    int more;

    do {
        u_int code = _ipuVdec(sys, VDEC_INCREMENT);
        switch (code) {
        case 35:                                    /* escape */
            more = 1;
            total += 33;
            break;
        case 0: {
            int bits = _peepBit(sys, 11);
            if (sys->isMpeg2 && bits == 15) {
                _flushBuf(sys, 11);
                more = 1;
                break;
            }
            _Error1(sys, "Invalid macroblock_address_increment code(0x%08x)", code);
            sys->error = 1;
            return 1;
        }
        case 34:                                    /* stuffing */
            more = 1;
            break;
        default:
            total += code;
            more = 0;
            break;
        }
    } while (more);
    return total;
}

/* 0x00353e88 (264 B) the slices of a picture; 0 when it was cut by an error */
int _pictureData0(MpegSys *sys)
{
    int nmb, r;

    sys->sprIndex = 0;
    sys->f2068 = 0;
    nmb = sys->mbWidth * sys->mbHeight;
    if (sys->structure != 3)
        nmb >>= 1;
    do {
        r = _slice0(sys, nmb);
    } while (r == 1 || r == 3);
    _waitIpuIdle(sys);
    if (!_waitBdecOut(sys))
        r = 2;
    while ((HW_READ32(D9_CHCR) >> 8) & 1)
        ;
    if (r == 0)
        _doMC(sys, sys->sprIndex == 0);
    if (r == 1 || r == 2)
        _Error(sys, "= Skip to the next picture =");
    return r == 0;
}

/* 0x00353f90 (304 B) the start of a slice */
int _sliceA0(MpegSys *sys, int nmb, int *address, int *increment, int mv[2][2][2])
{
    u_int code;
    int row, inc;

    sys->error = 0;
    _nextStartCode(sys);
    code = _peepBit(sys, 32);
    if (code < 0x101 || code > 0x1af) {
        _Error1(sys, "slice_start_code(0x%08x) out of range", code);
        return 2;
    }
    _flushBuf(sys, 32);
    row = _sliceB(sys);
    *increment = inc = _mbAddressIncrement(sys);
    if (sys->error) {
        _Error(sys, "_sliceA0(): error happens");
        return 1;
    }
    *address = ((row << 7) + (code & 0xff) - 1) * sys->mbWidth + inc - 1;
    *increment = 1;
    sys->dcReset = 1;
    mv[0][0][0] = mv[0][0][1] = mv[1][0][0] = mv[1][0][1] = 0;
    mv[0][1][0] = mv[0][1][1] = mv[1][1][0] = mv[1][1][1] = 0;
    return 0;
}

/* 0x003540c0 (496 B) decodes a slice; the motion compensation runs one macroblock behind.
   0 end of the picture, 1 error in the slice, 2 fatal, 3 end of the slice */
int _slice0(MpegSys *sys, int nmb)
{
    int mv[2][2][2];
    int select[2][2];
    int dmv[2];
    int address = 0;
    int increment = 0;
    int mbType, motionType, dctType;
    int r;

    r = _sliceA0(sys, nmb, &address, &increment, mv);
    if (r)
        return r;
    sys->error = 0;
    for (;;) {
        if (address >= nmb)
            return 0;
        sys->mc[sys->sprIndex].noResidual = 0;
        if (!_waitBdecOut(sys))
            return 2;
        if (increment == 0) {
            if (!_peepBit(sys, 23) || sys->error) {
                sys->error = 0;
                return 3;
            }
            increment = _mbAddressIncrement(sys);
            if (sys->error) {
                sys->error = 0;
                return 1;
            }
        }
        if (address >= nmb) {
            _Error(sys, "Too many macroblocks in picture");
            return 2;
        }
        if (increment == 1) {
            if (!_decMB0(sys, &mbType, &motionType, &dctType, mv, select, dmv)) {
                sys->error = 0;
                return 1;
            }
        } else {
            if (!_skipMB0(sys, mv, &motionType, select, &mbType)) {
                sys->error = 0;
                return 2;
            }
        }
        if (!_motionComp0(sys, address, increment, mbType, motionType, mv, select, dmv)) {
            sys->error = 0;
            return 2;
        }
        if (address)
            _doMC(sys, sys->sprIndex ^ 1);
        address++;
        sys->sprIndex ^= 1;
        increment--;
    }
}

/* 0x003542b0 (192 B) */
int _skipMB0(MpegSys *sys, int mv[2][2][2], int *motionType, int select[2][2], int *mbType)
{
    int ok = 1;

    sys->mc[sys->sprIndex].noResidual = 1;
    sys->dcReset = 1;
    if (sys->codingType == 2)
        mv[0][0][0] = mv[0][0][1] = mv[1][0][0] = mv[1][0][1] = 0;
    if (sys->structure == 3) {
        *motionType = 2;
    } else {
        *motionType = 1;
        select[0][0] = select[0][1] = sys->structure == 2;
    }
    if (sys->codingType == 1) {
        _Error(sys, "skiped macroblock in I picure is not allowed");
        ok = 0;
    }
    *mbType &= ~MB_INTRA;
    return ok;
}

/* 0x00354370 (1192 B) the header of a macroblock; its coefficients are left to the IPU */
int _decMB0(MpegSys *sys, int *mbType, int *motionType, int *dctType, int mv[2][2][2], int select[2][2], int *dmv)
{
    int count, isField, hasDmv, half;
    int type;

    HW_WRITE32(IPU_CTRL, (HW_READ32(IPU_CTRL) & 0xf8ffffff) | (sys->codingType << 24));
    *mbType = type = _ipuVdec(sys, VDEC_TYPE);
    if (type == 0) {
        _Error(sys, "Invalid macroblock_type code: 0");
        sys->error = 1;
        return 0;
    }
    if (type & (MB_FORWARD | MB_BACKWARD)) {
        if (sys->structure == 3 && sys->framePredFrameDct)
            *motionType = 2;
        else
            *motionType = _nextBit(sys, 2);
    } else if ((type & MB_INTRA) && sys->concealmentMv) {
        *motionType = sys->structure == 3 ? 2 : 1;
    }
    if (sys->structure == 3) {
        count = *motionType == 1 ? 2 : 1;
        isField = *motionType == 2;
    } else {
        count = *motionType == 2 ? 2 : 1;
        isField = 0;
    }
    hasDmv = *motionType == 3;
    half = !isField && sys->structure == 3;
    *dctType = sys->structure == 3 && !sys->framePredFrameDct && (*mbType & (MB_INTRA | MB_PATTERN)) ? _nextBit(sys, 1) : 0;
    if (*mbType & MB_QUANT)
        sys->quantiserScale = _nextBit(sys, 5);
    if ((*mbType & MB_FORWARD) || ((*mbType & MB_INTRA) && sys->concealmentMv)) {
        if (sys->isMpeg2)
            _motionVectors(sys, mv, dmv, select, 0, count, isField, sys->fCode[0][0] - 1, sys->fCode[0][1] - 1, hasDmv, half);
        else
            _motionVector(sys, mv[0][0], dmv, sys->forwardFCode - 1, sys->forwardFCode - 1, 0, 0, sys->fullPelForward);
    }
    if (sys->error)
        return 0;
    if (*mbType & MB_BACKWARD) {
        if (sys->isMpeg2)
            _motionVectors(sys, mv, dmv, select, 1, count, isField, sys->fCode[1][0] - 1, sys->fCode[1][1] - 1, 0, half);
        else
            _motionVector(sys, mv[0][1], dmv, sys->backwardFCode - 1, sys->backwardFCode - 1, 0, 0, sys->fullPelBackward);
    }
    if (sys->error)
        return 0;
    if ((*mbType & MB_INTRA) && sys->concealmentMv)
        _flushBuf(sys, 1);                          /* marker */
    if (*mbType & (MB_INTRA | MB_PATTERN)) {
        receiveDataFromIPU(sys->mc[sys->sprIndex].residual, 768);
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, ((*mbType & MB_INTRA) << 27) | (*dctType << 25) | ((sys->dcReset << 26) | 0x20000000)
                             | (sys->quantiserScale << 16));
    } else {
        sys->mc[sys->sprIndex].noResidual = 1;
    }
    sys->dcReset = 0;
    if (sys->error)
        return 0;
    if (!(*mbType & MB_INTRA))
        sys->dcReset = 1;
    if ((*mbType & MB_INTRA) && !sys->concealmentMv) {
        mv[0][0][0] = mv[0][0][1] = mv[1][0][0] = mv[1][0][1] = 0;
        mv[0][1][0] = mv[0][1][1] = mv[1][1][0] = mv[1][1][1] = 0;
    }
    if (sys->codingType == 2 && !(*mbType & (MB_INTRA | MB_FORWARD))) {
        mv[0][0][0] = mv[0][0][1] = mv[1][0][0] = mv[1][0][1] = 0;
        if (sys->structure == 3) {
            *motionType = 2;
        } else {
            *motionType = 1;
            select[0][0] = sys->structure == 2;
        }
    }
    return 1;
}

/* 0x00354818 (136 B) adds a difference to a component of the predicted vector, modulo its range */
void _addMotionCode(int *pred, int rSize, int code, int residual, int fullPel)
{
    int lim = 16 << rSize;
    int v = fullPel ? *pred >> 1 : *pred;

    if (code > 0) {
        v += ((code - 1) << rSize) + residual + 1;
        if (v >= lim)
            v -= lim * 2;
    } else if (code < 0) {
        v -= ((-code - 1) << rSize) + residual + 1;
        if (v < -lim)
            v += lim * 2;
    }
    *pred = fullPel ? v << 1 : v;
}

/* 0x003548a0 (416 B) the vectors of one direction (s: 0 forward, 1 backward) */
void _motionVectors(MpegSys *sys, int mv[2][2][2], int *dmv, int select[2][2], int s, int count, int isField,
                    int hSize, int vSize, int hasDmv, int half)
{
    if (count == 1) {
        if (!isField && !hasDmv)
            select[1][s] = select[0][s] = _nextBit(sys, 1);
        _motionVector(sys, mv[0][s], dmv, hSize, vSize, hasDmv, half, 0);
        mv[1][s][0] = mv[0][s][0];
        mv[1][s][1] = mv[0][s][1];
    } else {
        select[0][s] = _nextBit(sys, 1);
        _motionVector(sys, mv[0][s], dmv, hSize, vSize, hasDmv, half, 0);
        select[1][s] = _nextBit(sys, 1);
        _motionVector(sys, mv[1][s], dmv, hSize, vSize, hasDmv, half, 0);
    }
}

/* 0x00354a40 (336 B) */
void _motionVector(MpegSys *sys, int *mv, int *dmv, int hSize, int vSize, int hasDmv, int half, int fullPel)
{
    int code, residual;

    code = _ipuVdec(sys, VDEC_MOTION);
    residual = hSize != 0 && code != 0 ? _nextBit(sys, hSize) : 0;
    _addMotionCode(&mv[0], hSize, code, residual, fullPel);
    if (hasDmv)
        dmv[0] = _getDmVector(sys);
    code = _ipuVdec(sys, VDEC_MOTION);
    residual = vSize != 0 && code != 0 ? _nextBit(sys, vSize) : 0;
    if (half)
        mv[1] >>= 1;
    _addMotionCode(&mv[1], vSize, code, residual, fullPel);
    if (half)
        mv[1] <<= 1;
    if (hasDmv)
        dmv[1] = _getDmVector(sys);
}

/* 0x00354b90 (48 B) */
inline void _sendIpuCommand(MpegSys *sys, u_int cmd)
{
    HW_WRITE32(IPU_CMD, cmd);
    sys->bitsDirty = s_ipuTakesBits[cmd >> 28];
}

/* 0x00354bc0 (168 B) waits until the IPU is idle or in error; calls the user when it takes s64, for want of data */
inline void _waitIpuIdle(MpegSys *sys)
{
    int n = 0;

    while ((HW_READ32(IPU_CTRL) & (IPU_BUSY | IPU_ERROR)) == IPU_BUSY) {
        if (n++ > 5000) {
            _dispatchMpegCbNodata(sys->mp);
            n = 0;
        }
    }
}

/* 0x00354c68 (176 B) waits for the result of a command */
s64 _waitIpuIdle64(MpegSys *sys)
{
    int n = 0;
    s64 result;

    while ((result = (s64)HW_READ64(IPU_CMD)) < 0 && !(HW_READ32(IPU_CTRL) & IPU_ERROR)) {
        if (n++ > 5000) {
            _dispatchMpegCbNodata(sys->mp);
            n = 0;
        }
    }
    return result;
}

/* 0x00354d18 (376 B) decodes a variable length code; 0 is an error */
int _ipuVdec(MpegSys *sys, int table)
{
    int n = 0;
    int cmd;
    s64 result, top;
    u_int bp;

    _waitIpuIdle(sys);
    cmd = (table << 26) | 0x30000000;
    HW_WRITE32(IPU_CMD, cmd);
    sys->bitsDirty = s_ipuTakesBits[cmd >> 28];
    while ((result = (s64)HW_READ64(IPU_CMD)) < 0) {
        if (n++ > 5000) {
            _dispatchMpegCbNodata(sys->mp);
            n = 0;
        }
    }
    bp = HW_READ32(IPU_BP);
    top = (s64)IPU_READ_TOP();
    sys->bitBuf = (int)top;
    if (top < 0)
        sys->nBit = -(bp & 0x1f) & 0x1f;
    else
        sys->nBit = 32;
    sys->error = (int)result == 0;
    return (short)(u_short)result;
}

/* 0x00354e90 (264 B) the next n bits, without taking them */
u_int _peepBit(MpegSys *sys, int n)
{
    if (sys->bitsDirty || sys->nBit < n) {
        _waitIpuIdle(sys);
        _sendIpuCommand(sys, 0x40000000);
        sys->bitBuf = (int)_waitIpuIdle64(sys);
        sys->nBit = 32;
    }
    return (u_int)sys->bitBuf >> (32 - n);
}

/* 0x00354f98 (240 B) */
void _flushBuf(MpegSys *sys, int n)
{
    _waitIpuIdle(sys);
    _sendIpuCommand(sys, n | 0x40000000);
    sys->bitBuf = (int)_waitIpuIdle64(sys);
    sys->nBit = 32;
}

/* 0x00355088 (336 B) takes n bits */
u_int _nextBit(MpegSys *sys, int n)
{
    u_int bits;

    _waitIpuIdle(sys);
    if (sys->bitsDirty || sys->nBit < n) {
        _sendIpuCommand(sys, 0x40000000);
        sys->bitBuf = (int)_waitIpuIdle64(sys);
    }
    bits = (u_int)sys->bitBuf >> (32 - n);
    sys->nBit = 32;
    _sendIpuCommand(sys, n | 0x40000000);
    sys->bitBuf = (int)_waitIpuIdle64(sys);
    return bits;
}

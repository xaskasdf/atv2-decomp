// cc: 2.9+2.96 -O2 -G0
/* libmpeg: motion compensation: which blocks of which reference images make a macroblock */
#include "mpeg.h"

extern void _Error(MpegSys *sys, char *msg);
extern void _Error1(MpegSys *sys, char *msg, int value);
extern void dmaRefImage(MpegSys *sys);
extern void _dualPrimeVector(MpegSys *sys, int out[2][2], int *dmv, int x, int y);
extern void _copyAddRefImage(u_int image, u_int prediction, u_int residual); /* 0x003538e8 */
extern void _copyRefImage(u_int image, u_int residual); /* 0x00353948 */
typedef void (*McFunc)(McBlock *);
extern McFunc s_lumaFunc[8]; /* 0x00410870 */
extern McFunc s_chromaFunc[8]; /* 0x00410890 */

#define MB_INTRA    1
#define MB_PATTERN  2
#define MB_BACKWARD 4
#define MB_FORWARD  8

void _getAllRefs(MpegSys *sys, int x, int y, int mbType, int motionType, int mv[2][2][2], int select[2][2], int *dmv);
void _getRef0(MpegSys *sys, RefImage *ref, int srcField, int dstField, int rowOffset, int height, int x, int y,
              int mvx, int mvy, int isField, int average);

/* 0x00351c60 (592 B) prepares the compensation of a macroblock and starts the DMA of its references */
int _motionComp0(MpegSys *sys, int address, int increment, int mbType, int motionType, int mv[2][2][2],
                 int select[2][2], int *dmv)
{
    int intra = mbType & MB_INTRA;
    int column = address % sys->mbWidth;
    int row = address / sys->mbWidth;
    int x = column * 16;
    int y = row * 16;

    if (intra) {
        while ((HW_READ32(D9_CHCR) >> 8) & 1)
            ;
        sys->mc[sys->sprIndex].hasRef = 0;
    } else {
        if (motionType < 1 || motionType > 3) {
            _Error1(sys, "Invalid modion type -- ignored(%d)", motionType);
            sys->error = 1;
            return 0;
        }
        _getAllRefs(sys, x, y, mbType, motionType, mv, select, dmv);
        while ((HW_READ32(D9_CHCR) >> 8) & 1)
            ;
        dmaRefImage(sys);
        sys->mc[sys->sprIndex].hasRef = 1;
    }
    if (increment == 1 && (mbType & MB_PATTERN))
        sys->mc[sys->sprIndex].coded = 1;
    else
        sys->mc[sys->sprIndex].coded = 0;
    sys->mc[sys->sprIndex].intra = intra;
    if (sys->structure == 3) {
        sys->mc[sys->sprIndex].dst = sys->frame[2]->addr + (column * sys->frame[2]->mbHeight + row) * 384;
    } else {
        RefImage *image = sys->structure == 2 ? sys->bottom[2] : sys->top[2];
        sys->mc[sys->sprIndex].dst = image->addr + (column * image->mbHeight + row) * 384;
    }
    return 1;
}

/* 0x00351eb0 (1800 B) the predictions of a macroblock */
void _getAllRefs(MpegSys *sys, int x, int y, int mbType, int motionType, int mv[2][2][2], int select[2][2], int *dmv)
{
    int dual[2][2];
    int average = 0;
    int same = 1;           /* the reference is the first field of this same frame */

    sys->mc[sys->sprIndex].nRef = 0;
    if ((mbType & MB_FORWARD) || sys->codingType == 2) {
        if (sys->structure == 3) {
            if (motionType == 2 || !(mbType & MB_FORWARD)) {
                _getRef0(sys, sys->frame[0], 0, 0, 0, 16, x, y, mv[0][0][0], mv[0][0][1], 0, 0);
            } else if (motionType == 1) {
                _getRef0(sys, sys->frame[0], select[0][0], 0, 0, 8, x, y, mv[0][0][0], mv[0][0][1] >> 1, 1, 0);
                _getRef0(sys, sys->frame[0], select[1][0], 1, 0, 8, x, y, mv[1][0][0], mv[1][0][1] >> 1, 1, 0);
            } else if (motionType == 3) {
                _dualPrimeVector(sys, dual, dmv, mv[0][0][0], mv[0][0][1] >> 1);
                _getRef0(sys, sys->frame[0], 0, 0, 0, 8, x, y, mv[0][0][0], mv[0][0][1] >> 1, 1, 0);
                _getRef0(sys, sys->frame[0], 1, 0, 0, 8, x, y, dual[0][0], dual[0][1], 1, 1);
                _getRef0(sys, sys->frame[0], 1, 1, 0, 8, x, y, mv[0][0][0], mv[0][0][1] >> 1, 1, 0);
                _getRef0(sys, sys->frame[0], 0, 1, 0, 8, x, y, dual[1][0], dual[1][1], 1, 1);
            } else {
                _Error1(sys, "(a) invalid motion_type(%d)-0", motionType);
            }
        } else {
            int isBottom = sys->structure == 2;
            RefImage *ref[2][2];
            int typeP = 2;

            same = 0;
            ref[0][0] = sys->top[0];
            ref[0][1] = sys->bottom[0];
            ref[1][0] = sys->top[1];
            ref[1][1] = sys->bottom[1];
            if (sys->codingType == typeP && sys->secondField)
                same = isBottom != select[0][0];
            if (motionType == 1 || !(mbType & MB_FORWARD)) {
                _getRef0(sys, ref[same][select[0][0]], 0, 0, 0, 16, x, y, mv[0][0][0], mv[0][0][1], 0, 0);
            } else if (motionType == 2) {
                _getRef0(sys, ref[same][select[0][0]], 0, 0, 0, 8, x, y, mv[0][0][0], mv[0][0][1], 0, 0);
                same = 0;
                if (sys->codingType == 2 && sys->secondField) {
                    if (isBottom != select[1][0])
                        same = 1;
                }
                _getRef0(sys, ref[same][select[1][0]], 0, 0, 8, 8, x, y, mv[1][0][0], mv[1][0][1], 0, 0);
            } else if (motionType == 3) {
                same = 0;
                if (sys->secondField)
                    same = 1;
                _dualPrimeVector(sys, dual, dmv, mv[0][0][0], mv[0][0][1]);
                _getRef0(sys, ref[0][isBottom], 0, 0, 0, 16, x, y, mv[0][0][0], mv[0][0][1], 0, 0);
                _getRef0(sys, ref[same][!isBottom], 0, 0, 0, 16, x, y, dual[0][0], dual[0][1], 0, 1);
            } else {
                _Error1(sys, "(b) invalid motion_type(%d)-1", motionType);
            }
        }
        average = 1;
    }
    if (mbType & MB_BACKWARD) {
        if (sys->structure == 3) {
            same = 1;
            if (motionType == 2) {
                _getRef0(sys, sys->frame[1], 0, 0, 0, 16, x, y, mv[0][1][0], mv[0][1][1], 0, average);
            } else {
                _getRef0(sys, sys->frame[1], select[0][1], 0, 0, 8, x, y, mv[0][1][0], mv[0][1][1] >> 1, same, average);
                _getRef0(sys, sys->frame[1], select[1][1], 1, 0, 8, x, y, mv[1][1][0], mv[1][1][1] >> 1, same, average);
            }
        } else {
            if (motionType == 1) {
                _getRef0(sys, select[0][1] ? sys->bottom[1] : sys->top[1], 0, 0, 0, 16, x, y, mv[0][1][0], mv[0][1][1], 0, average);
            } else if (motionType == 2) {
                _getRef0(sys, select[0][1] ? sys->bottom[1] : sys->top[1], 0, 0, 0, 8, x, y, mv[0][1][0], mv[0][1][1], 0, average);
                _getRef0(sys, select[1][1] ? sys->bottom[1] : sys->top[1], 0, 0, 8, 8, x, y, mv[1][1][0], mv[1][1][1], 0, average);
            } else {
                _Error1(sys, "(c) invalid motion_type(%d)-2", motionType);
            }
        }
    }
}

/* 0x003525b8 (1056 B) one prediction: where its 2x2 reference macroblocks are and how they are interpolated */
void _getRef0(MpegSys *sys, RefImage *ref, int srcField, int dstField, int rowOffset, int height, int x, int y,
              int mvx, int mvy, int isField, int average)
{
    u_int prediction = sys->prediction;
    int lumaIndex, mb;
    int n = sys->mc[sys->sprIndex].nRef;
    McBlock *luma = &sys->mc[sys->sprIndex].luma[n];
    McBlock *chroma = &sys->mc[sys->sprIndex].chroma[n];
    int px, py, halfX, halfY;
    int mbx, mby, cmbx, cmby;
    int cmvx, cmvy, cheight, coffset;
    u_int src, src2;

    px = (mvx >> 1) + x;
    if (isField)
        py = ((mvy >> 1) << 1) + (rowOffset + srcField) + y;
    else
        py = (mvy >> 1) + (rowOffset + srcField) + y;
    mbx = px >> 4;
    mby = py >> 4;
    mb = mbx * ref->mbHeight + mby;
    py -= mby * 16;
    luma->x = px - mbx * 16;
    luma->dst = prediction + (dstField + rowOffset) * 32;
    halfY = mvy & 1;
    halfX = mvx & 1;
    if (halfY) {
        if (py + (height << isField) >= 16) {
            int rows = (16 >> isField) - (py >> isField) - 1;
            luma->rows = rows;
            luma->rowsBelow = height - rows;
        } else {
            luma->rows = height;
            luma->rowsBelow = 0;
        }
    } else {
        if (py + (height << isField) >= 17) {
            int rows = (16 >> isField) - (py >> isField);
            luma->rows = rows;
            luma->rowsBelow = height - rows;
        } else {
            luma->rows = height;
            luma->rowsBelow = 0;
        }
    }
    src = sys->mc[sys->sprIndex].spr + n * (4 * 384);
    {
        int offset = py * 16;
        int offsetRight;
        luma->left = (MacroBlock *)(src + offset);
        offsetRight = offset + 2 * 384;
        luma->right = (MacroBlock *)(src + offsetRight);
    }
    luma->stride = 16 << isField;
    cmvx = mvx / 2;
    cmvy = mvy / 2;
    lumaIndex = (average << 2) | (halfX << 1) | halfY;
    cheight = height >> 1;
    coffset = rowOffset >> 1;
    px = (cmvx >> 1) + (x >> 1);
    if (isField)
        py = ((cmvy >> 1) << 1) + (coffset + srcField) + (y >> 1);
    else
        py = (cmvy >> 1) + (coffset + srcField) + (y >> 1);
    cmbx = px >> 3;
    cmby = py >> 3;
    halfX = cmvx & 1;
    py -= cmby * 8;
    halfY = cmvy & 1;
    chroma->x = px - cmbx * 8;
    {
        int offset = (dstField + coffset) * 16 + 512;
        chroma->dst = prediction + offset;
    }
    if (halfY) {
        if (py + (cheight << isField) >= 8) {
            int rows = (8 >> isField) - (py >> isField) - 1;
            chroma->rows = rows;
            chroma->rowsBelow = cheight - rows;
        } else {
            chroma->rows = cheight;
            chroma->rowsBelow = 0;
        }
    } else {
        if (py + (cheight << isField) >= 9) {
            int rows = (8 >> isField) - (py >> isField);
            chroma->rows = rows;
            chroma->rowsBelow = cheight - rows;
        } else {
            chroma->rows = cheight;
            chroma->rowsBelow = 0;
        }
    }
    src2 = ((cmbx - mbx) * 2 + (cmby - mby)) * 384 + src;
    {
        int offset = py * 8 + 256;
        int offsetRight;
        chroma->left = (MacroBlock *)(src2 + offset);
        offsetRight = offset + 2 * 384;
        chroma->right = (MacroBlock *)(src2 + offsetRight);
    }
    chroma->stride = 8 << isField;
    sys->mc[sys->sprIndex].lumaFunc[n] = s_lumaFunc[lumaIndex];
    sys->mc[sys->sprIndex].left[n] = (MacroBlock *)(ref->addr + mb * 384);
    sys->mc[sys->sprIndex].right[n] = (MacroBlock *)(ref->addr + (mb + ref->mbHeight) * 384);
    sys->mc[sys->sprIndex].chromaFunc[n] = s_chromaFunc[(average << 2) | (halfX << 1) | halfY];
    sys->mc[sys->sprIndex].nRef++;
}

/* 0x003529d8 (544 B) makes the macroblock: predictions in the scratchpad, plus the residual */
void _doMC(MpegSys *sys, int index)
{
    int i;

    if (sys->mc[index].hasRef) {
        for (i = 0; i < sys->mc[index].nRef; i++) {
            sys->mc[index].lumaFunc[i](&sys->mc[index].luma[i]);
            sys->mc[index].chromaFunc[i](&sys->mc[index].chroma[i]);
        }
    }
    if (sys->mc[index].intra && sys->mc[index].noResidual)
        _Error(sys, "intra && skip MB");
    if (sys->mc[index].intra)
        _copyRefImage(sys->mc[index].dst, sys->mc[index].residual);
    else if (sys->mc[index].noResidual)
        _copyRefImage(sys->mc[index].dst, sys->prediction);
    else
        _copyAddRefImage(sys->mc[index].dst, sys->prediction, sys->mc[index].residual);
}

/* Private state of the MPEG decoder library (one per sceMpeg, in the user's work area) */
#ifndef SDK_LIBMPEG_MPEG_H
#define SDK_LIBMPEG_MPEG_H
#include "types.h"
#include "../include/kernel.h"
#include "../include/hw.h"              /* HW_READ32() ..: the registers, `sync` and `ei` under names; functions of the port with SDK_PORTABLE */

struct MpegSys;

typedef struct { u_char y[256], cb[64], cr[64]; } MacroBlock;    /* 4:2:0 */

typedef struct {            /* the user's handle */
    int width;              /*  0 */
    int height;             /*  4 */
    int frameCount;         /*  8 */
    s64  pts;               /* 16 */
    s64  dts;               /* 24 */
    u_long flags;           /* 32 */
    s64  pts2nd;            /* 40 */
    s64  dts2nd;            /* 48 */
    u_long flags2nd;        /* 56 */
    struct MpegSys *sys;    /* 64 */
} sceMpeg;

typedef struct {            /* argument of the callback of a stream */
    int type;               /*  0 CB_STR */
    u_char *header;         /*  4 */
    u_char *data;           /*  8 */
    u_int len;              /* 12 */
    s64  pts;               /* 16 */
    s64  dts;               /* 24 */
} CbDataStr;

typedef union {             /* argument of the other callbacks */
    int type;
    s64  space[4];
} CbData;

typedef struct {
    int type;               /*  0 */
    s64  pts;               /*  8 */
    s64  dts;               /* 16 */
} CbTimeStamp;

typedef struct {
    int type;
    char *message;
} CbError;

typedef int (*MpegCallback)(sceMpeg *mp, void *cbdata, void *anyData);

enum { CB_ERROR = 0, CB_NODATA, CB_STOPDMA, CB_RESTARTDMA, CB_BACKGROUND, CB_TIMESTAMP, CB_STR };

typedef struct { MpegCallback func; void *data; } CallbackEntry;

typedef struct {            /* callback of one stream of a PSS */
    u_long id;              /*  0 */
    u_long mask;            /*  8 */
    MpegCallback func;      /* 16 */
    void *data;             /* 20 */
} StrCallback;

typedef struct {            /* linear allocator over the work area */
    u_int base;             /*  0 */
    u_int size;             /*  4 */
    u_int current;          /*  8 */
    u_int mark;             /* 12 */
} WorkArea;

typedef struct {            /* a reference image and the picture information it was decoded with */
    u_int addr;             /*  0 uncached accelerated */
    int width;              /*  4 */
    int height;             /*  8 */
    int mbWidth;            /* 12 */
    int mbHeight;           /* 16 */
    s64  pts;               /* 24 */
    s64  dts;               /* 32 */
    int valid;              /* 40 */
    int codingType;         /* 44 */
    int structure;          /* 48 */
    int progressiveSeq;     /* 52 */
    int progressiveFrame;   /* 56 */
    int topFieldFirst;      /* 60 */
    int repeatFirstField;   /* 64 */
    int centerH[3];         /* 68 */
    int centerV[3];         /* 80 */
    int displayWidth;       /* 92 */
    int displayHeight;      /* 96 */
} RefImage;                 /* 104 bytes */

typedef struct {            /* one prediction: a block interpolated from the reference macroblocks in the scratchpad */
    u_int dst;              /*  0 */
    int x;                  /*  4 byte offset in the first macroblock column */
    int rows;               /*  8 rows until the macroblocks below start */
    int rowsBelow;          /* 12 */
    int stride;             /* 16 */
    MacroBlock *left;       /* 20 first row, in the left macroblock column */
    MacroBlock *right;      /* 24 and in the right one */
} McBlock;                  /* 28 bytes */

typedef struct {            /* the motion compensation of one macroblock */
    u_int spr;              /*   0 scratchpad address of the reference macroblocks */
    u_int residual;         /*   4 scratchpad address of the IPU's output */
    MacroBlock *left[4];    /*   8 of each prediction: the two macroblock columns in the reference image */
    MacroBlock *right[4];   /*  24 */
    void (*lumaFunc[4])(McBlock *);     /*  40 */
    void (*chromaFunc[4])(McBlock *);   /*  56 */
    McBlock luma[4];        /*  72 */
    McBlock chroma[4];      /* 184 */
    u_int dst;              /* 296 the macroblock in the image being decoded */
    int nRef;               /* 300 predictions */
    int intra;              /* 304 */
    int coded;              /* 308 */
    int hasRef;             /* 312 */
    int noResidual;         /* 316 */
} McWork;                   /* 320 bytes */

typedef struct MpegSys {
    int eos;                /*    0 end of the sequence */
    int nPending;           /*    4 pictures decoded and not shown */
    int started;            /*    8 */
    CallbackEntry cb[7];    /*   12 */
    StrCallback *strCb;     /*   68 */
    int nStrCb;             /*   72 */
    sceIpuDmaEnv dmaEnv;    /*   76 */
    int ptsEnabled;         /*  112 */
    s64  ptsStep;           /*  120 */
    int lastPts;            /*  128 */
    s64  ptsFields;         /*  136 */
    int ptsOdd;             /*  144 */
    int maxI, maxP, maxB;   /*  148 decode mode: pictures to decode of each type, -1 all */
    int nI, nP, nB;         /*  160 */
    int firstFrame;         /*  172 */
    int convert;            /*  176 convert to RGB */
    int out180[6];          /*  180 pan-scan centre offsets */
    int outWidth;           /*  204 */
    int outHeight;          /*  208 */
    int firstField;         /*  212 */
    u_int image;            /*  216 user's buffer */
    int imageWidth;         /*  220 */
    int imageHeight;        /*  224 */
    int imageSize;          /*  228 in macroblocks */
    int usePrevRef;         /*  232 */
    int pad236;
    s64  newPts;            /*  240 */
    int newPtsState;        /*  248 */
    MacroBlock *refBuf[3];       /*  252 */
    WorkArea work;          /*  264 */
    int frameNo;            /*  280 */
    int error;              /*  284 */
    int secondField;        /*  288 */
    int hsize;              /*  292 */
    int vsize;              /*  296 */
    int mbWidth;            /*  300 */
    int mbHeight;           /*  304 */
    int bitRate;            /*  308 */
    int vbvSize;            /*  312 */
    int progressiveSeq;     /*  316 */
    int chromaFormat;       /*  320 */
    int matrixCoeff;        /*  324 */
    int displayWidth;       /*  328 */
    int displayHeight;      /*  332 */
    int codingType;         /*  336 1 I, 2 P, 3 B */
    int fullPelForward;     /*  340 */
    int forwardFCode;       /*  344 */
    int fullPelBackward;    /*  348 */
    int backwardFCode;      /*  352 */
    int fCode[2][2];        /*  356 */
    int structure;          /*  372 1 top, 2 bottom, 3 frame */
    int topFieldFirst;      /*  376 */
    int framePredFrameDct;  /*  380 */
    int concealmentMv;      /*  384 */
    int repeatFirstField;   /*  388 */
    int progressiveFrame;   /*  392 */
    int centerH[3];         /*  396 */
    int centerV[3];         /*  408 */
    int closedGop;          /*  420 */
    int brokenLink;         /*  424 */
    int temporalRef;        /*  428 */
    int dcReset;             /*  432 */
    int quantiserScale;     /*  436 */
    RefImage *frame[4];     /*  440 backward, forward, current, spare for B */
    RefImage *top[4];       /*  456 */
    RefImage *bottom[4];    /*  472 */
    RefImage frameImage[3]; /*  488 */
    RefImage topImage[3];   /*  800 */
    RefImage bottomImage[3];/* 1112 */
    McWork mc[2];           /* 1424 one is decoded while the other is compensated */
    int sprIndex;           /* 2064 */
    int f2068;              /* 2068 */
    int bitsDirty;          /* 2072 bitBuf no longer holds the next bits */
    u_int prediction;       /* 2076 scratchpad address of the predicted macroblock */
    int done;               /* 2080 an image was output */
    s64  pts;               /* 2088 */
    s64  dts;               /* 2096 */
    int bitBuf;             /* 2104 the next bits of the stream */
    int nBit;               /* 2108 */
    int loadIntraQM;        /* 2112 */
    int loadNonIntraQM;     /* 2116 */
    int isMpeg2;            /* 2120 */
    int gopBase;            /* 2124 */
    int lastTemporalRef;    /* 2128 */
    int gopStart;           /* 2132 */
    sceMpeg *mp;            /* 2136 */
    int pad2140[9];
    u_long tags[264];       /* 2176 DMA tags of the stream, two words each */
} MpegSys;                  /* 4288 bytes */

/* the next bits of the stream, read as plain memory: the original has no volatile here */
#ifdef SDK_PORTABLE
#define IPU_READ_TOP() HW_READ64(0x10002030)
#else
#define IPU_READ_TOP() (*(s64 *)0x10002030)
#endif

/* addresses of the hardware registers, for HW_READ32() and its like */
#define IPU_CMD     0x10002000
#define IPU_CTRL    0x10002010
#define IPU_BP      0x10002020
#define D3_CHCR     0x1000b000
#define D3_MADR     0x1000b010
#define D3_QWC      0x1000b020
#define D4_CHCR     0x1000b400
#define D4_MADR     0x1000b410
#define D4_QWC      0x1000b420
#define D4_TADR     0x1000b430
#define D8_CHCR     0x1000d000     /* fromSPR */
#define D8_MADR     0x1000d010
#define D8_QWC      0x1000d020
#define D8_SADR     0x1000d080
#define D9_CHCR     0x1000d400     /* toSPR */
#define D9_MADR     0x1000d410
#define D9_QWC      0x1000d420
#define D9_TADR     0x1000d430
#define D9_SADR     0x1000d480
#define D_STAT      0x1000e010
#define D_ENABLER   0x1000f520
#define D_ENABLEW   0x1000f590
#define PHYS(p)     ((u_int)(p) & 0x0fffffff)

#endif

/* Program stream (PSS) demultiplexer: bit reader and packet descriptions */
#ifndef SDK_LIBMPEG_PSS_H
#define SDK_LIBMPEG_PSS_H
#include "types.h"

typedef struct {        /* reads a ring (or linear) buffer bit by bit, most significant first */
    u_long bits;        /*  0 left aligned window of the stream */
    u_char *base;       /*  8 where bit 0 of the stream is */
    u_char *next;       /* 12 next byte to load */
    u_int nbits;        /* 16 valid bits in the window */
    u_long pos;         /* 24 bits consumed so far */
    u_char *ring;       /* 32 */
    u_char *ringEnd;    /* 36 */
    int ringSize;       /* 40 */
} SysBit;

typedef struct {        /* pack header */
    u_int scrExt;       /*  0 */
    u_int scrLo;        /*  4 */
    u_int scrHi;        /*  8 */
    int hasSystemHeader;/* 12 */
    int pad[2];
} PackHeader;

typedef struct {        /* one PES packet */
    u_long id;          /*  0 stream id << 32 | private sub id */
    int length;         /*  8 */
    int scrambling;     /* 12 */
    s64  pts;           /* 16 */
    s64  dts;           /* 24 */
    int dataPos;        /* 32 bit position of the payload */
    int dataSize;       /* 36 */
    int headerPos;      /* 40 bit position of the packet */
} PesPacket;

typedef struct {        /* what a stream type looks like in a packet */
    u_long id;
    u_long mask;
} StreamType;

#endif

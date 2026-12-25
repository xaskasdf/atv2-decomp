// cc: 2.9+2.96 -O2 -G0
/* PSS demultiplexer: the bit reader over a ring buffer and the stream id table */
#include "pss.h"
#include "mpeg.h"

extern StreamType s_streamType[10]; /* 0x00410918 */
void _sysbitFlush(SysBit *sb, int n);

/* 0x003570a0 (56 B) starts reading at ptr */
void _sysbitInit(SysBit *sb, u_char *ptr, u_char *ring, int ringSize)
{
    sb->next = sb->base = ptr;
    sb->bits = 0;
    sb->nbits = 0;
    sb->pos = 0;
    sb->ring = ring;
    sb->ringEnd = ring + ringSize;
    sb->ringSize = ringSize;
    _sysbitFlush(sb, 0);
}

/* 0x003570d8 (32 B) the next n bits, not consumed */
int _sysbitNext(SysBit *sb, int n)
{
    return sb->bits >> (64 - n);
}

/* 0x003570f8 (152 B) consumes n bits and refills the window */
void _sysbitFlush(SysBit *sb, int n)
{
    sb->bits <<= n;
    sb->nbits -= n;
    while (sb->nbits <= 56) {
        sb->bits |= (u_long)*sb->next++ << (56 - sb->nbits);
        if (sb->next >= sb->ringEnd)
            sb->next = sb->ring;
        sb->nbits += 8;
    }
    sb->pos += n;
}

/* 0x00357190 (80 B) reads n bits */
u_int _sysbitGet(SysBit *sb, int n)
{
    u_int v = _sysbitNext(sb, n);
    _sysbitFlush(sb, n);
    return v;
}

/* 0x003571e0 (72 B) reads a marker bit */
u_int _sysbitMarker(SysBit *sb)
{
    u_int v = _sysbitNext(sb, 1);
    _sysbitFlush(sb, 1);
    return v;
}

/* 0x00357228 (88 B) skips n bytes */
void _sysbitJump(SysBit *sb, int n)
{
    sb->bits = 0;
    sb->nbits = 0;
    sb->pos += n * 8;
    sb->next = sb->base + (int)(sb->pos >> 3);
    if (sb->next >= sb->ringEnd)
        sb->next -= sb->ringSize;
    _sysbitFlush(sb, 0);
}

/* 0x00357280 (48 B) the address of a bit position */
u_char *_sysbitPtr(SysBit *sb, int pos)
{
    u_char *p = sb->base + (pos >> 3);
    if (p >= sb->ringEnd)
        p -= sb->ringSize;
    return p;
}

/* 0x003572b0 (136 B) the packet id of channel ch of a stream type */
u_long _type2id(u_int type, int ch)
{
    u_long id = 0;
    int shift = 0;

    if (type < 10) {
        switch (s_streamType[type].mask) {
        case 0xffffffffff: shift = 0; break;
        case 0xffff000000: shift = 24; break;
        case 0xff00000000: shift = 32; break;
        }
        id = s_streamType[type].id | ((u_long)ch << shift);
    }
    return id;
}

/* 0x00357338 (512 B) the reverse: stream type and channel of a packet id */
int _id2type(int *type, int *ch, u_long id)
{
    int found = 0;
    u_int i;
    u_long sub = id >> 24;
    u_long stream = id >> 32;
    int low = id & 0xffff;
    u_long mask, want, m, chMask;

    for (i = 0; i < 10 && !found; i++) {
        mask = s_streamType[i].mask;
        switch (mask) {
        case 0xffffffffff:
            m = id & 0xffffff0000;
            if (m == s_streamType[i].id) {
                *type = i;
                *ch = low;
                found = 1;
            }
            break;
        case 0xffff000000:
            want = s_streamType[i].id;
            switch (want) {
            case 0xbd20000000: m = id & 0xffe0000000; chMask = 0x1f; break;
            case 0xbd80000000:
            case 0xbd88000000:
            case 0xbd90000000:
            case 0xbda0000000: m = id & 0xfff8000000; chMask = 7; break;
            default: m = id & 0xffff000000; chMask = 0; break;
            }
            if (m == want) {
                *type = i;
                *ch = sub & chMask;
                found = 1;
            }
            break;
        case 0xff00000000:
            want = s_streamType[i].id;
            if (want == 0xe000000000) {
                m = id & 0xf000000000;
                chMask = 0xf;
            } else if (want == 0xc000000000) {
                m = id & 0xe000000000;
                chMask = 0x1f;
            } else {
                m = id & mask;
                chMask = 0;
            }
            if (m == want) {
                *type = i;
                *ch = stream & chMask;
                found = 1;
            }
            break;
        }
    }
    return found;
}

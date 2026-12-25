// cc: 2.9+2.96 -O2 -G0
/* PSS demultiplexer: packs, packets and the callbacks of the streams */
#include "pss.h"
#include "mpeg.h"

extern StreamType s_streamType[10]; /* 0x00410918 */
extern void _sysbitInit(SysBit *sb, u_char *ptr, u_char *ring, int ringSize);
extern int _sysbitNext(SysBit *sb, int n); /* 0x003570d8 */
extern u_int _sysbitGet(SysBit *sb, int n);
extern u_int _sysbitMarker(SysBit *sb);
extern void _sysbitJump(SysBit *sb, int n);
extern u_char *_sysbitPtr(SysBit *sb, int pos);
extern u_long _type2id(u_int type, int ch);
extern void _Error(MpegSys *sys, char *msg);

int _pack_header(SysBit *sb, PackHeader *ph);
int _system_header(SysBit *sb, PackHeader *ph);
int _PES_packet(MpegSys *sys, SysBit *sb, PesPacket *pes);

/* 0x00357538 (760 B) hands the packets of a piece of a ring buffer to their callbacks; returns the bytes used */
int sceMpegDemuxPssRing(sceMpeg *mp, u_char *buf, int size, u_char *ring, int ringSize)
{
    SysBit bits, *sb;
    struct { PackHeader pack; PesPacket pes; } hdr, *h = &hdr;
    CbDataStr cb;
    MpegSys *sys = mp->sys;
    MpegCallback otherFunc = 0;     /* the callback of the streams without one */
    void *otherData = 0;
    StrCallback *str = sys->strCb;
    int used = 0;
    int go = 1;
    int i = 0;
    int pos;

    _sysbitInit(&bits, buf, ring, ringSize);
    sb = &bits;
    for (; !otherFunc && i < sys->nStrCb; i++) {
        if (str[i].id == 0xbdff000000) {
            otherFunc = str[i].func;
            otherData = str[i].data;
        }
    }
    do {
        if (_sysbitNext(sb, 32) == 0x1ba)
            _pack_header(sb, &h->pack);
        while (_sysbitNext(sb, 24) == 1 && _sysbitNext(sb, 32) != 0x1ba && _sysbitNext(sb, 32) != 0x1b9
               && sb->pos < size * 8 && go) {
            _PES_packet(sys, sb, &h->pes);
            if (sb->pos > size * 8)
                continue;
            for (i = 0; i < sys->nStrCb; i++) {
                if (str[i].id == (h->pes.id & str[i].mask)) {
                    pos = h->pes.headerPos;
                    cb.type = CB_STR;
                    cb.header = _sysbitPtr(sb, pos);
                    cb.data = _sysbitPtr(sb, h->pes.dataPos);
                    cb.len = h->pes.dataSize;
                    cb.pts = h->pes.pts;
                    cb.dts = h->pes.dts;
                    go = str[i].func(mp, &cb, str[i].data);
                    break;
                }
            }
            if (i == sys->nStrCb && otherFunc) {
                pos = h->pes.headerPos;
                cb.type = CB_STR;
                cb.header = _sysbitPtr(sb, pos);
                cb.data = _sysbitPtr(sb, h->pes.dataPos);
                cb.len = h->pes.dataSize;
                cb.pts = h->pes.pts;
                cb.dts = h->pes.dts;
                go = otherFunc(mp, &cb, otherData);
            }
            if (go)
                used = sb->pos >> 3;
        }
        if (sb->pos > size * 8)
            break;
    } while (_sysbitNext(sb, 32) == 0x1ba);
    return used;
}

/* 0x00357830 (32 B) the same for a linear buffer */
int sceMpegDemuxPss(sceMpeg *mp, u_char *buf, int size)
{
    return sceMpegDemuxPssRing(mp, buf, size, 0, -1);
}

/* 0x00357850 (248 B) registers the callback of a stream; returns the previous one */
MpegCallback sceMpegAddStrCallback(sceMpeg *mp, int type, int ch, MpegCallback func, void *data)
{
    MpegSys *sys = mp->sys;
    MpegCallback old = 0;
    u_long id;
    StrCallback *str = sys->strCb;
    int i;

    id = _type2id(type, ch);
    for (i = 0; i < sys->nStrCb; i++) {
        if (id == str[i].id) {
            old = str[i].func;
            break;
        }
    }
    if (i < 64) {
        str[i].id = id;
        str[i].mask = s_streamType[type].mask;
        str[i].func = func;
        str[i].data = data;
        sys->nStrCb++;
    }
    return old;
}

/* 0x00357948 (336 B) pack header (000001ba) with its system header */
int _pack_header(SysBit *sb, PackHeader *ph)
{
    u_int a, b, c, n, i;

    _sysbitGet(sb, 34);
    a = _sysbitGet(sb, 3);
    _sysbitMarker(sb);
    b = _sysbitGet(sb, 15);
    _sysbitMarker(sb);
    c = _sysbitGet(sb, 15);
    _sysbitMarker(sb);
    ph->scrExt = _sysbitGet(sb, 9);
    _sysbitGet(sb, 30);
    n = _sysbitGet(sb, 3);
    ph->scrLo = (a << 30) | (b << 15) | c;
    ph->scrHi = (a >> 2) & 1;
    for (i = 0; i < n; i++)
        _sysbitGet(sb, 8);
    if (_sysbitNext(sb, 32) == 0x1bb) {
        ph->hasSystemHeader = 1;
        _system_header(sb, ph);
    } else {
        ph->hasSystemHeader = 0;
    }
    return 1;
}

/* 0x00357a98 (112 B) system header, skipped */
int _system_header(SysBit *sb, PackHeader *ph)
{
    _sysbitGet(sb, 56);
    _sysbitGet(sb, 40);
    while (_sysbitNext(sb, 1) == 1)
        _sysbitGet(sb, 24);
    return 1;
}

/* a 33 bit PTS or DTS with its markers */
static inline u_long getTimeStamp(SysBit *sb)
{
    u_int a, b, c, lo, hi;

    _sysbitGet(sb, 4);
    a = _sysbitGet(sb, 3);
    _sysbitMarker(sb);
    b = _sysbitGet(sb, 15);
    _sysbitMarker(sb);
    c = _sysbitGet(sb, 15);
    _sysbitMarker(sb);
    lo = (a << 30) | (b << 15) | c;
    hi = (a >> 2) & 1;
    return ((u_long)hi << 32) | lo;
}

/* 0x00357b08 (1456 B) parses a packet header and skips its payload */
int _PES_packet(MpegSys *sys, SysBit *sb, PesPacket *pes)
{
    /* bits of the optional fields, by ES_rate, trick mode, copy info and CRC flags */
    u_char skip[16] = { 0, 16, 8, 24, 8, 24, 16, 32, 24, 40, 32, 48, 32, 48, 40, 56 };
    u_int ptsDts, escr, flags, ext, headerLen;
    u_int n, i;
    int start, rest, size, left;

    pes->headerPos = sb->pos;
    _sysbitGet(sb, 24);
    pes->id = (u_long)_sysbitGet(sb, 8) << 32;
    pes->length = _sysbitGet(sb, 16);
    pes->dts = -1;
    pes->pts = -1;
    if (pes->id != 0xbc00000000 && pes->id != 0xbe00000000 && pes->id != 0xbf00000000 && pes->id != 0xf000000000
        && pes->id != 0xf100000000 && pes->id != 0xff00000000 && pes->id != 0xf200000000 && pes->id != 0xf800000000) {
        _sysbitGet(sb, 2);
        pes->scrambling = _sysbitGet(sb, 2);
        _sysbitGet(sb, 4);
        ptsDts = _sysbitGet(sb, 2);
        escr = _sysbitGet(sb, 1);
        flags = _sysbitGet(sb, 4);
        ext = _sysbitGet(sb, 1);
        headerLen = _sysbitGet(sb, 8);
        start = sb->pos;
        if (ptsDts & 2) {
            pes->pts = getTimeStamp(sb);
        }
        if (ptsDts == 3) {
            pes->dts = getTimeStamp(sb);
        }
        if (escr == 1)
            _sysbitGet(sb, 48);
        if (flags)
            _sysbitGet(sb, skip[flags]);
        if (ext == 1) {
            u_int priv = _sysbitGet(sb, 1);
            u_int pack = _sysbitGet(sb, 1);
            u_int seq = _sysbitGet(sb, 1);
            u_int std = _sysbitGet(sb, 1);
            u_int ext2;
            _sysbitGet(sb, 3);
            ext2 = _sysbitGet(sb, 1);
            if (priv == 1) {
                _sysbitGet(sb, 48);
                _sysbitGet(sb, 48);
                _sysbitGet(sb, 32);
            }
            if (pack == 1) {
                _Error(sys, "pack_header_field_flag needs to be '0' in PS\n");
                return 0;
            }
            if (seq == 1)
                _sysbitGet(sb, 16);
            if (std == 1)
                _sysbitGet(sb, 16);
            if (ext2 == 1) {
                _sysbitMarker(sb);
                n = _sysbitGet(sb, 7);
                for (i = 0; i < n; i++)
                    _sysbitGet(sb, 8);
            }
        }
        rest = headerLen - (int)((sb->pos - start) >> 3);
        if (rest)
            _sysbitJump(sb, rest);
        size = pes->length - headerLen;
        left = size - 3;
        pes->dataSize = left;
        pes->dataPos = sb->pos;
        if (pes->id == 0xbd00000000) {
            pes->id |= _sysbitGet(sb, 32);
            left = size - 7;
        }
        if (left)
            _sysbitJump(sb, left);
    } else if (pes->id == 0xbc00000000 || pes->id == 0xbf00000000 || pes->id == 0xf000000000
               || pes->id == 0xf100000000 || pes->id == 0xff00000000 || pes->id == 0xf200000000
               || pes->id == 0xf800000000) {
        size = pes->length;
        if (pes->id == 0xbf00000000) {
            pes->id |= _sysbitGet(sb, 32);
            size -= 4;
        }
        if (size)
            _sysbitJump(sb, size);
    } else if (pes->id == 0xbe00000000) {
        if (pes->length)
            _sysbitJump(sb, pes->length);
    }
    return 1;
}

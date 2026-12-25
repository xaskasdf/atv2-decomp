// cc: 2.96 -O2 -G0
/* DME client: numbers in packets, low byte first */
#include "../inc/dme_types.h"


/* 0x0038cd50 (32 B) */
int PackChar(u8 *p, s8 v)
{
    if (p == 0) return NET_ERR_ARG;
    *p = v;
    return 0;
}

/* 0x0038cd70 (40 B) */
int UnpackChar(s8 *p, s8 *v)
{
    if (p == 0) return NET_ERR_ARG;
    if (v == 0) return NET_ERR_ARG;
    *v = *p;
    return 0;
}

/* 0x0038cd98 (32 B) */
int PackByte(u8 *p, u8 v)
{
    if (p == 0) return NET_ERR_ARG;
    *p = v;
    return 0;
}

/* 0x0038cdb8 (40 B) */
int UnpackByte(u8 *p, u8 *v)
{
    if (p == 0) return NET_ERR_ARG;
    if (v == 0) return NET_ERR_ARG;
    *v = *p;
    return 0;
}

/* 0x0038cde0 (40 B) */
int PackSignedShort(u8 *p, s16 v)
{
    if (p == 0) return NET_ERR_ARG;
    p[0] = v;
    p[1] = v >> 8;
    return 0;
}

/* 0x0038ce08 (56 B) */
int UnpackSignedShort(u8 *p, s16 *v)
{
    if (p == 0) return NET_ERR_ARG;
    if (v == 0) return NET_ERR_ARG;
    *v = p[0];
    *v |= p[1] << 8;
    return 0;
}

/* 0x0038ce40 (40 B) */
int PackShort(u8 *p, u16 v)
{
    if (p == 0) return NET_ERR_ARG;
    p[0] = v;
    p[1] = v >> 8;
    return 0;
}

/* 0x0038ce68 (56 B) */
int UnpackShort(u8 *p, u16 *v)
{
    if (p == 0) return NET_ERR_ARG;
    if (v == 0) return NET_ERR_ARG;
    *v = p[0];
    *v |= p[1] << 8;
    return 0;
}

/* 0x0038cea0 (56 B) */
int PackSignedInt(u8 *p, s32 v)
{
    if (p == 0) return NET_ERR_ARG;
    *p++ = v;
    *p++ = v >> 8;
    *p++ = v >> 16;
    *p = v >> 24;
    return 0;
}

/* 0x0038ced8 (96 B) */
int UnpackSignedInt(u8 *p, s32 *v)
{
    if (p == 0) return NET_ERR_ARG;
    if (v == 0) return NET_ERR_ARG;
    *v = *p++;
    *v |= *p++ << 8;
    *v |= *p++ << 16;
    *v |= *p << 24;
    return 0;
}

/* 0x0038cf38 (56 B) */
int PackInt(u8 *p, u32 v)
{
    if (p == 0) return NET_ERR_ARG;
    *p++ = v;
    *p++ = v >> 8;
    *p++ = v >> 16;
    *p = v >> 24;
    return 0;
}

/* 0x0038cf70 (96 B) */
int UnpackInt(u8 *p, u32 *v)
{
    if (p == 0) return NET_ERR_ARG;
    if (v == 0) return NET_ERR_ARG;
    *v = *p++;
    *v |= *p++ << 8;
    *v |= *p++ << 16;
    *v |= *p << 24;
    return 0;
}

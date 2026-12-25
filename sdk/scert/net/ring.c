// cc: 2.96 -O2 -G0
/* A ring of bytes */
#include "net.h"

extern int memAllocClear(void *out, unsigned long size); /* 0x0037cd28 */
extern int memFree(void *p); /* 0x0037cd98 */
int ringGetUsed(Ring *r, u32 *n);
int ringGetUsedRun(Ring *r, u32 *n);
int ringGetFree(Ring *r, u32 *n);
int ringAlign(Ring *r, u8 move);
int ringAlignWith(Ring *r, u8 move, void *scratch);

/* 0x00383ad0 (160 B) a ring of size bytes; scratch: for ringAlign, may be 0 */
int ringInit(Ring *r, u32 size, void *scratch)
{
    if (r == 0) return RING_ERR_ARG;
    if (size == 0) return RING_ERR_ARG;
    memset(r, 0, sizeof(Ring));
    if (memAllocClear(&r->data, size) != 0) return RING_ERR_MEMORY;
    if (r->data == 0) return RING_ERR_MEMORY;
    r->scratch = scratch;
    r->size = size;
    r->write = 0;
    r->used = 0;
    r->read = 0;
    return RING_OK;
}

/* 0x00383b70 (80 B) frees the buffer */
int ringFree(Ring *r)
{
    if (r == 0) return RING_ERR_ARG;
    if (r->data != 0) memFree(&r->data);
    r->read = 0;
    r->write = 0;
    r->size = 0;
    r->used = 0;
    return RING_OK;
}

/* 0x00383bc0 (32 B) forgets the data */
int ringReset(Ring *r)
{
    if (r == 0) return RING_ERR_ARG;
    r->read = 0;
    r->write = 0;
    r->used = 0;
    return RING_OK;
}

/* 0x00383be0 (168 B) drops n bytes at the reading end */
int ringSkip(Ring *r, u32 n)
{
    u32 used = 0;
    u32 run;
    int e;

    if (r == 0) return RING_ERR_ARG;
    if (n != 0) {
        e = ringGetUsed(r, &used);
        if (e != 0) return e;
        if (used >= n) {
            run = r->size - r->read;
            if (n < run) r->read += n;
            else r->read = n - run;
            r->used -= n;
        } else {
            return RING_ERR_COUNT;
        }
        e = ringAlign(r, 0);
        if (e != 0) return e;
    }
    return RING_OK;
}

/* 0x00383c88 (168 B) n bytes were written in place */
int ringAdvance(Ring *r, u32 n)
{
    u32 room = 0;
    u32 run;
    int e;

    if (r == 0) return RING_ERR_ARG;
    if (n != 0) {
        e = ringGetFree(r, &room);
        if (e != 0) return e;
        if (room >= n) {
            run = r->size - r->write;
            if (n < run) r->write += n;
            else r->write = n - run;
            r->used += n;
        } else {
            return RING_ERR_COUNT;
        }
        e = ringAlign(r, 0);
        if (e != 0) return e;
    }
    return RING_OK;
}

/* 0x00383d30 (272 B) the second part of a wrapped block is taken from the start of src again (as in the original) */
int ringPut(Ring *r, const u8 *src, u32 n)
{
    u32 room = 0;
    u32 run;
    int e;

    if (r == 0) return RING_ERR_ARG;
    if (src == 0) return RING_ERR_ARG;
    if (n == 0) return RING_ERR_ARG;
    e = ringGetFree(r, &room);
    if (e != 0) return e;
    if (room >= n) {
        run = r->size - r->write;
        if (run >= n) {
            memcpy(r->data + r->write, src, n);
            r->used += n;
            r->write += n;
            if (r->write == r->size) r->write = 0;
        } else {
            n -= run;
            memcpy(r->data + r->write, src, run);
            r->used += run;
            memcpy(r->data, src, n);
            r->used += n;
            r->write = n;
        }
    } else {
        return RING_ERR_COUNT;
    }
    return RING_OK;
}

/* 0x00383e40 (224 B) copies n bytes, which stay in the ring */
int ringPeek(u8 *dst, Ring *r, u32 n)
{
    u32 used = 0;
    u32 run = 0;
    int e;

    if (dst == 0) return RING_ERR_ARG;
    if (r == 0) return RING_ERR_ARG;
    if (n == 0) return RING_ERR_ARG;
    e = ringGetUsed(r, &used);
    if (e != 0) return e;
    if (used >= n) {
        e = ringGetUsedRun(r, &run);
        if (e != 0) return e;
        if (run >= n) {
            memcpy(dst, r->data + r->read, n);
        } else {
            memcpy(dst, r->data + r->read, run);
            memcpy(dst + run, r->data, n - run);
        }
    } else {
        return RING_ERR_COUNT;
    }
    return RING_OK;
}

/* 0x00383f20 (80 B) ringAlignWith and the ring's own scratch buffer */
int ringAlign(Ring *r, u8 move)
{
    if (r == 0) return RING_ERR_ARG;
    if (move != 0 && r->scratch == 0) return RING_ERR_NO_SCRATCH;
    return ringAlignWith(r, move, r->scratch);
}

/* 0x00383f70 (208 B) puts the start of the data at 0: always when it is empty, else only when asked to */
int ringAlignWith(Ring *r, u8 move, void *scratch)
{
    u32 used = 0;
    int e;

    if (r == 0) return RING_ERR_ARG;
    if (move != 0 && scratch == 0) return RING_ERR_ARG;
    if (r->read != 0) {
        e = ringGetUsed(r, &used);
        if (e != 0) return e;
        if (used == 0) {
            r->read = 0;
            r->write = 0;
        } else if (move == 1) {
            e = ringPeek(scratch, r, used);
            if (e != 0) return e;
            e = ringReset(r);
            if (e != 0) return e;
            e = ringPut(r, scratch, used);
            if (e != 0) return e;
        }
    }
    return RING_OK;
}

/* 0x00384040 (40 B) bytes in the ring */
int ringGetUsed(Ring *r, u32 *n)
{
    if (r == 0) return RING_ERR_ARG;
    if (n == 0) return RING_ERR_ARG;
    *n = r->used;
    return RING_OK;
}

/* 0x00384068 (88 B) used bytes up to the end of the buffer */
int ringGetUsedRun(Ring *r, u32 *n)
{
    if (r == 0) return RING_ERR_ARG;
    if (n == 0) return RING_ERR_ARG;
    if (r->used != 0) {
        if (r->read < r->write) *n = r->write - r->read;
        else *n = r->size - r->read;
    } else {
        *n = 0;
    }
    return RING_OK;
}

/* 0x003840c0 (48 B) bytes of room */
int ringGetFree(Ring *r, u32 *n)
{
    if (r == 0) return RING_ERR_ARG;
    if (n == 0) return RING_ERR_ARG;
    *n = r->size - r->used;
    return RING_OK;
}

/* 0x003840f0 (80 B) free bytes up to the end of the buffer */
int ringGetFreeRun(Ring *r, u32 *n)
{
    if (r == 0) return RING_ERR_ARG;
    if (n == 0) return RING_ERR_ARG;
    if (r->used == r->size) *n = 0;
    else if (r->write >= r->read) *n = r->size - r->write;
    else *n = r->read - r->write;
    return RING_OK;
}

/* 0x00384140 (112 B) where to read; an error when the ring is empty */
int ringGetReadPointer(Ring *r, u8 **p)
{
    u32 used = 0;
    int e;

    if (r == 0) return RING_ERR_ARG;
    if (p == 0) return RING_ERR_ARG;
    e = ringGetUsed(r, &used);
    if (e != 0) return e;
    if (used != 0) *p = r->data + r->read;
    else return RING_ERR_COUNT;
    return RING_OK;
}

/* 0x003841b0 (112 B) where to write; an error when the ring is full */
int ringGetWritePointer(Ring *r, u8 **p)
{
    u32 room = 0;
    int e;

    if (r == 0) return RING_ERR_ARG;
    if (p == 0) return RING_ERR_ARG;
    e = ringGetFree(r, &room);
    if (e != 0) return e;
    if (room != 0) *p = r->data + r->write;
    else return RING_ERR_COUNT;
    return RING_OK;
}

/* 0x00384220 (80 B) the data goes over the end of the buffer */
int ringIsWrapped(Ring *r, u8 *wrapped)
{
    int e = RING_ERR_ARG;
    int valid = r != 0;

    if (r != 0 && wrapped != 0) {
        if (r->read < r->write) *wrapped = 0;
        else if (r->used == 0) *wrapped = 0;
        else if (r->read == 0) *wrapped = 0;
        else *wrapped = valid;
        e = RING_OK;
    }
    return e;
}

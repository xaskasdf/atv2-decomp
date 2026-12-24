/* Quad2D.cpp - curated reconstruction of the TU at 0x1a9890-0x1aa3ef (no
 * asserts; the name is ours): the 2D points and quads (Vec2[4]) of the
 * portal visibility (see curated/search_node.h). Gates.cpp ends before
 * it; SimpleThrillCamera follows at 0x1aa3f0.
 *
 * The quads go clockwise (y up). Quad_Clip gives what two convex quads
 * share, as a quad: the overlap when it has four corners, else the box
 * around it.
 *
 * Checked against the disassembly.
 */
#include "curated/search_node.h"

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

/* a point as the class it is: its constructor runs for every local */
struct Vec2K : Vec2 {
    Vec2K() { Vec2_ctor(this); }
    Vec2K &operator=(const Vec2 &o) { x = o.x; y = o.y; return *this; }
};

/* a.x (b.y - c.y) + b.x (c.y - a.y) + c.x (a.y - b.y) < 0: a, b, c turn
   clockwise (inlined) */
static inline int Vec2_Clockwise(const Vec2 *a, const Vec2 *b, const Vec2 *c)
{
    return (a->x * (b->y - c->y) + b->x * (c->y - a->y)) + c->x * (a->y - b->y) < 0.0f;
}

/* 0x001a9890 (16 B) */
Vec2 *Vec2_Make(Vec2 *out, float x, float y)
{
    out->x = x;
    out->y = y;
    return out;
}

/* 0x001a98a0 (8 B) */
Vec2 *Vec2_ctor(Vec2 *self)
{
    return self;
}

/* 0x001a98b0 (248 B) the segments b .. a and c .. d: 1 and the point where
   they cross, 0 when they do not (or are parallel) */
int Seg_Intersect(const Vec2 *a, const Vec2 *b, const Vec2 *c, const Vec2 *d, Vec2 *out)
{
    float ex;
    float ey;
    float fx;
    float fy;
    float gx;
    float gy;
    float det;
    float inv;
    float t;
    float u;
    float num;

    gx = d->x - b->x;
    gy = d->y - b->y;
    ex = a->x - b->x;
    fx = d->x - c->x;
    ey = a->y - b->y;
    fy = d->y - c->y;
    det = ex * fy - fx * ey;
    if (det == 0.0f)
        return 0;
    inv = 1.0f / det;
    num = gx * fy - gy * fx;
    t = num * inv;
    if (t < 0.0f || !(t <= 1.0f))
        return 0;
    u = ex * gy - ey * gx;
    u *= inv;
    if (u < 0.0f || !(u <= 1.0f))
        return 0;
    out->x = b->x + ex * t;
    out->y = b->y + ey * t;
    return 1;
}

/* 0x001a99b0 (68 B) */
void Quad_Set(Vec2 *dst, const Vec2 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

/* 0x001a9a00 (68 B) the x, y of four points */
void Quad_SetFromVec4(Vec2 *dst, const Vec4 *src)
{
    dst[0].x = src[0].x;
    dst[0].y = src[0].y;
    dst[1].x = src[1].x;
    dst[1].y = src[1].y;
    dst[2].x = src[2].x;
    dst[2].y = src[2].y;
    dst[3].x = src[3].x;
    dst[3].y = src[3].y;
}

/* 0x001a9a50 (68 B) the same as Quad_Set */
void Quad_Assign(Vec2 *dst, const Vec2 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

/* 0x001a9aa0 (384 B) whether each corner turns clockwise (or goes
   straight on) */
int Quad_IsConvex(const Vec2 *q)
{
    Vec2K n[4], e[4];
    s32 i, j;

    for (i = 0; i < 4; i++) {
        j = (i + 1) & 3;
        e[i].x = q[j].x - q[i].x;
        e[i].y = q[j].y - q[i].y;
    }
    for (i = 0; i < 4; i++) {
        n[i].x = -e[i].y;
        n[i].y = e[i].x;
        if (!(n[i].x * e[(i + 1) & 3].x + n[i].y * e[(i + 1) & 3].y <= 0.0f))
            return 0;
    }
    return 1;
}

/* 0x001a9c20 (688 B) what the convex quads clip and quad share, into out:
   one of them when it is inside the other, else the corners inside the
   other and where the edges cross, sorted when four (made a box when that
   is not convex), else their box. 0 when they miss. */
int Quad_Clip(const Vec2 *clip, const Vec2 *quad, Vec2 *out)
{
    Vec2K pts[24], unused[4], hit;
    s32 n, inClip, inQuad, i, j;

    (void)unused;
    n = 0;
    inClip = 0;
    inQuad = 0;
    for (i = 0; i < 4; i++) {
        if (Quad_Contains(clip, quad[i])) {
            pts[n++] = quad[i];
            inClip++;
        }
    }
    if (inClip == 4) {
        Quad_Set(out, quad);
        return 1;
    }
    for (i = 0; i < 4; i++) {
        if (Quad_Contains(quad, clip[i])) {
            pts[n++] = clip[i];
            inQuad++;
        }
    }
    if (inQuad == 4) {
        Quad_Set(out, clip);
        return 1;
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            if (Seg_Intersect(&clip[i], &clip[(i + 1) & 3], &quad[j], &quad[(j + 1) & 3], &hit))
                pts[n++] = hit;
        }
    }
    if (n == 0)
        return 0;
    if (n == 4) {
        Quad_Set(out, pts);
        Quad_Sort(out);
        if (!Quad_IsConvex(out))
            Quad_Bound(out, pts, n);
    } else {
        Quad_Bound(out, pts, n);
    }
    return 1;
}

/* 0x001a9ed0 (344 B) the box around count points (from min x, max y
   round); nothing when there are none */
void Quad_Bound(Vec2 *out, const Vec2 *pts, s32 count)
{
    float minX, maxX, maxY, minY;
    s32 i;

    if (!(count <= 0)) {
        minX = maxX = pts[0].x;
        maxY = minY = pts[0].y;
        for (i = 1; i < count; i++) {
            if (pts[i].x < minX)
                minX = pts[i].x;
            if (!(pts[i].x <= maxX))
                maxX = pts[i].x;
            if (pts[i].y < minY)
                minY = pts[i].y;
            if (!(pts[i].y <= maxY))
                maxY = pts[i].y;
        }
        {
            Vec2 t;

            Vec2_Make(&t, minX, maxY);
            out[0] = t;
        }
        {
            Vec2 t;

            Vec2_Make(&t, maxX, maxY);
            out[1] = t;
        }
        {
            Vec2 t;

            Vec2_Make(&t, maxX, minY);
            out[2] = t;
        }
        {
            Vec2 t;

            Vec2_Make(&t, minX, minY);
            out[3] = t;
        }
    }
}

/* v[i] (Vec2::operator[], inlined) */
static inline float &V2(Vec2 &v, s32 i)
{
    return (&v.x)[i];
}

/* 0x001aa030 (240 B) whether p is inside the quad, its corners clockwise
   (on no edge's outer side) */
int Quad_Contains(const Vec2 *q, Vec2 p)
{
    float py = p.y;
    float px = p.x;
    Vec2 n, r;                                              /* (empty Vec2 ctors) */
    s32 i;

    Vec2_ctor(&n);
    Vec2_ctor(&r);
    for (i = 0; i < 4; i++) {
        V2(n, 0) = q[i].y - q[(i + 1) & 3].y;
        V2(n, 1) = q[(i + 1) & 3].x - q[i].x;
        V2(r, 0) = px - q[i].x;
        V2(r, 1) = py - q[i].y;
        if (!(V2(n, 0) * V2(r, 0) + V2(n, 1) * V2(r, 1) <= 0.0f))
            return 0;
    }
    return 1;
}

/* 0x001aa120 (716 B) the corners reordered clockwise round the quad (the
   first one kept), by the turns of their triangles */
#pragma optimization_level 4
void Quad_Sort(Vec2 *q)
{
    Vec2K t[4];

    t[0] = q[0];
    t[1] = q[1];
    t[2] = q[2];
    t[3] = q[3];
    if (Vec2_Clockwise(&q[0], &q[1], &q[2])) {
        if (Vec2_Clockwise(&q[2], &q[3], &q[0]))
            return;                                         /* 0 1 2 3 */
        if (Vec2_Clockwise(&q[1], &q[3], &q[2])) {
            q[2] = t[3];                                    /* 0 1 3 2 */
            q[3] = t[2];
        } else {
            q[1] = t[3];                                    /* 0 3 1 2 */
            q[2] = t[1];
            q[3] = t[2];
        }
    } else if (Vec2_Clockwise(&q[0], &q[3], &q[2])) {
        q[1] = t[3];                                        /* 0 3 2 1 */
        q[3] = t[1];
    } else if (Vec2_Clockwise(&q[1], &q[3], &q[0])) {
        q[1] = t[2];                                        /* 0 2 1 3 */
        q[2] = t[1];
    } else {
        q[1] = t[2];                                        /* 0 2 3 1 */
        q[2] = t[3];
        q[3] = t[1];
    }
}
#pragma optimization_level reset

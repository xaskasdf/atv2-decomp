/* SimpleCutSceneCamera.cpp - curated reconstruction of TU
 * "SimpleCutSceneCamera.cpp" (0x1ae910-0x1afd6f, asserts at 0x423140):
 * the cut-scene camera (vtable 0x454710 : CameraBehavior; see
 * curated/camera_behavior.h). StringTable.cpp ends before it;
 * FirstPersonCam.cpp follows at 0x1afd70.
 *
 * A track file holds a header { 2, frames, records per frame } and per
 * record a direction, an up and a position (3 floats each) and a field of
 * view. When it is missing, the .vue file of the same name (lines
 * "CAMERA <name> <3 floats> dir up position fov", z up) is turned into
 * one first. GetView steps the time, picks the frame and, when smooth,
 * goes between it and the next by Catmull-Rom; the camera takes the
 * direction and up (no look-at).
 *
 * Checked against the disassembly.
 */
#include "curated/vu0.h"
#include "curated/camera_behavior.h"
#include "curated/vtables.h"
#include "curated/data_access.h"                /* File_* */
#include "curated/v4.h"                 /* V4: the vector class */

/* Stand-in: the original TU had, before the functions below, one the linker
   dropped as unused, and which is not known. All that is left of it is that it
   made a runtime call with two integer arguments (a double or 64-bit
   operation): the compiler never clears its mask of runtime-call argument
   registers, so every later runtime call of the TU lists $a0 and $a1 and no
   temporary is put there. Unused: its own section, which the linker drops
   again. */
static double Stripped_RuntimeCall(double a, double b)
{
    return a * b;
}

/* a Vec4 set from its four components, returned (inlined; its arguments are
   read last to first) */
static inline Vec4 *Vec4SetV_(Vec4 *v, float x, float y, float z, float w)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->w = w;
    return v;
}
#define VEC4_SETV(p, x, y, z, w)  Vec4SetV_((p), (x), (y), (z), (w))

extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern Vec4 *Vec4_ctor(Vec4 *self);                                             /* 0x0011a3d0 */
extern "C" char *strcat(char *dst, const char *src);                                /* 0x0036f788 */
extern "C" int   strncasecmp(const char *a, const char *b, u32 n);                      /* 0x0036fd20 */
extern int   sscanf(const char *s, const char *fmt, ...);                       /* 0x0036f498 */

static const char kFile[] = "SimpleCutSceneCamera.cpp";

/* the vector header's origin (static initializer 0x0044e050; its X, Y and
   Z axes follow, not used) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498a60 */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x00498a70 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x00498a80 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x00498a90 (not used) */

/* a point passed by value as one quadword (the callee copies it with lq / sq) */
typedef unsigned int CsQ128 __attribute__((mode(TI)));
typedef union CsPoint { CsQ128 q; Vec4 v; } CsPoint;
struct CsBlend : V4 {
    CsBlend(float h00, float bx, float by, float bz, float h01, float cx, float cy, float cz, float h10, const Vec4 &m1, float h11, const Vec4 &m2)
        : V4(V4_UNSET)
    {
        float s;

        s = h00 * bx + h01 * cx;
        s = s + h10 * m1.x;
        x = s + h11 * m2.x;
        s = h00 * by + h01 * cy;
        s = s + h10 * m1.y;
        y = s + h11 * m2.y;
        s = h00 * bz + h01 * cz;
        s = s + h10 * m1.z;
        z = s + h11 * m2.z;
        w = 1.0f;
    }
};

CsBlend SimpleCutSceneCamera_CatmullRom(SimpleCutSceneCamera *self, float t, CsPoint p0, CsPoint p1, CsPoint p2, CsPoint p3);
float SimpleCutSceneCamera_CatmullRomF(SimpleCutSceneCamera *self, float t, float p0, float p1,
                                       float p2, float p3);

/* a tangent: half the difference of two points, passed by its components
   (inlined) */
static inline void CsTan(Vec4 &v, float x, float y, float z)
{
    v = V4(0.5f * x, 0.5f * y, 0.5f * z, 1.0f);
}

/* delete[] of an array new[] made (its 16-byte header first) (inlined) */
static inline void DeleteArray(void *p)
{
    if (p != NULL && p != NULL)
        Mem_FreeUntagged((u8 *)p - 0x10);
}

/* a Vec3 as a point (inlined) */
static inline void Vec4_FromVec3(Vec4 *v, const Vec3 *s)
{
    v->x = s->x;
    v->y = s->y;
    v->z = s->z;
    v->w = 1.0f;
}

/* 0x001ae910 (144 B) */
SimpleCutSceneCamera *SimpleCutSceneCamera_ctor(SimpleCutSceneCamera *self)
{
    CameraBehavior_ctor(&self->base);
    self->base.vptr = SimpleCutSceneCamera_vtable;
    VU0_SET_DEFAULT(&self->offset);
    self->fov = 80.0f;
    self->fps = 30.0f;
    self->time = 0.0f;
    self->playing = 1;
    self->reverse = 0;
    self->loop = 0;
    self->startFrame = 0;
    self->endFrame = 0;
    self->frame = 0;
    self->frameCount = 0;
    self->dirs = NULL;
    self->ups = NULL;
    self->positions = NULL;
    self->fovs = NULL;
    self->offset = s_origin;                                /* (after vf0) */
    self->smooth = 1;
    return self;
}

/* 0x001ae9a0 (104 B) vtable slot 4: the track freed */
SimpleCutSceneCamera *SimpleCutSceneCamera_dtor(SimpleCutSceneCamera *self, short flag)
{
    if (self != NULL) {
        self->base.vptr = SimpleCutSceneCamera_vtable;
        SimpleCutSceneCamera_FreeTrack(self);
        CameraBehavior_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001aea10 (36 B) the track of file (when given) loaded, offset by
   offset */
void SimpleCutSceneCamera_Play(SimpleCutSceneCamera *self, const char *file, s32 loop,
                               const Vec4 *offset)
{
    self->loop = loop;
    if (file != NULL)
        SimpleCutSceneCamera_Load(self, file, offset);
}

/* 0x001aea40 (64 B) the same (loop set only with a file), and smooth */
int SimpleCutSceneCamera_Play2(SimpleCutSceneCamera *self, const char *file, s32 loop,
                               const Vec4 *offset, s32 smooth)
{
    if (file != NULL)
        SimpleCutSceneCamera_Play(self, file, loop, offset);
    self->smooth = smooth;
    return 1;
}

/* 0x001aea80 (1836 B) vtable slot 3: the track's frame for the time
   stepped by dt (backwards when reverse; at the range's end it wraps when
   loop, else stops), the position (plus offset), direction, up and field
   of view; between frames by Catmull-Rom when smooth. Stopped, only
   *lookSet (0). */
void SimpleCutSceneCamera_GetView(SimpleCutSceneCamera *self, s32 *lookSet, float dt, Vec4 *pos,
                                  Vec4 *lookAt, float *fov, Vec4 *dir, Vec4 *up, float *roll)
{
    Vec4 p, d, u, q[4], qd[4], qu[4];                       /* (vf0) */
    float f, qf[4], v, t;
    s32 prev, next, next2, interp, i;

    VU0_SET_DEFAULT(&p);
    VU0_SET_DEFAULT(&d);
    VU0_SET_DEFAULT(&u);
    VU0_SET_DEFAULT(&q[0]);
    VU0_SET_DEFAULT(&q[1]);
    VU0_SET_DEFAULT(&q[2]);
    VU0_SET_DEFAULT(&q[3]);
    VU0_SET_DEFAULT(&qd[0]);
    VU0_SET_DEFAULT(&qd[1]);
    VU0_SET_DEFAULT(&qd[2]);
    VU0_SET_DEFAULT(&qd[3]);
    VU0_SET_DEFAULT(&qu[0]);
    VU0_SET_DEFAULT(&qu[1]);
    VU0_SET_DEFAULT(&qu[2]);
    VU0_SET_DEFAULT(&qu[3]);
    (void)lookAt;
    (void)roll;
    interp = 0;
    if (self->playing == 0) {
        *lookSet = 0;
        return;
    }
    if (self->reverse == 1) {
        self->time -= dt;
        v = self->time * self->fps;
        FTOI_STORE(i, v);
        if (!(v <= (float)i))
            self->frame = i + 1;
        else
            self->frame = i;
        if (self->frame <= self->startFrame) {
            if (self->loop != 0) {
                self->frame = self->endFrame;
                self->time = (float)self->endFrame / self->fps;
            } else {
                self->frame = self->startFrame;
                self->time = (float)self->startFrame / self->fps;
                self->playing = 0;
            }
        }
        if (self->endFrame != self->startFrame && self->frame != self->startFrame) {
            interp = 1;
            t = (float)self->frame - self->time * self->fps;
            next = self->frame - 1;
            if (self->frame == self->endFrame)
                prev = self->frame;
            else
                prev = self->frame + 1;
            if (self->frame == self->startFrame + 1)
                next2 = next;
            else
                next2 = next - 1;
        }
    } else {
        self->time += dt;
        FTOI_STORE(self->frame, self->time * self->fps);
        if (!(self->frame < self->endFrame)) {
            if (self->loop != 0) {
                self->frame = self->startFrame;
                self->time = (float)self->startFrame / self->fps;
            } else {
                self->frame = self->endFrame;
                self->playing = 0;
            }
        }
        if (self->startFrame != self->endFrame && self->frame != self->endFrame) {
            interp = 1;
            t = self->time * self->fps - (float)self->frame;
            next = self->frame + 1;
            if (self->frame == self->startFrame)
                prev = self->frame;
            else
                prev = self->frame - 1;
            if (self->frame == self->endFrame - 1)
                next2 = next;
            else
                next2 = next + 1;
        }
    }

    Vec4_FromVec3(&p, &self->positions[self->frame]);
    Vec4_FromVec3(&d, &self->dirs[self->frame]);
    Vec4_FromVec3(&u, &self->ups[self->frame]);
    f = self->fovs[self->frame];
    if (self->smooth != 0 && interp) {
        Vec4_FromVec3(&q[0], &self->positions[prev]);
        Vec4_FromVec3(&q[1], &self->positions[self->frame]);
        Vec4_FromVec3(&q[2], &self->positions[next]);
        Vec4_FromVec3(&q[3], &self->positions[next2]);
        Vec4_FromVec3(&qd[0], &self->dirs[prev]);
        Vec4_FromVec3(&qd[1], &self->dirs[self->frame]);
        Vec4_FromVec3(&qd[2], &self->dirs[next]);
        Vec4_FromVec3(&qd[3], &self->dirs[next2]);
        Vec4_FromVec3(&qu[0], &self->ups[prev]);
        Vec4_FromVec3(&qu[1], &self->ups[self->frame]);
        Vec4_FromVec3(&qu[2], &self->ups[next]);
        Vec4_FromVec3(&qu[3], &self->ups[next2]);
        qf[0] = self->fovs[prev];
        qf[1] = self->fovs[self->frame];
        qf[2] = self->fovs[next];
        qf[3] = self->fovs[next2];
        *(CsBlend *)&p = SimpleCutSceneCamera_CatmullRom(self, t, *(CsPoint *)&q[0], *(CsPoint *)&q[1], *(CsPoint *)&q[2], *(CsPoint *)&q[3]);
        *(CsBlend *)&d = SimpleCutSceneCamera_CatmullRom(self, t, *(CsPoint *)&qd[0], *(CsPoint *)&qd[1], *(CsPoint *)&qd[2], *(CsPoint *)&qd[3]);
        *(CsBlend *)&u = SimpleCutSceneCamera_CatmullRom(self, t, *(CsPoint *)&qu[0], *(CsPoint *)&qu[1], *(CsPoint *)&qu[2], *(CsPoint *)&qu[3]);
        f = SimpleCutSceneCamera_CatmullRomF(self, t, qf[0], qf[1], qf[2], qf[3]);
    }
    p.x += self->offset.x;
    p.y += self->offset.y;
    p.z += self->offset.z;
    if (pos != NULL)
        *pos = p;
    if (dir != NULL)
        *dir = d;
    if (up != NULL)
        *up = u;
    if (fov != NULL)
        *fov = f;
    *lookSet = 0;
}

/* 0x001af1b0 (396 B) the Catmull-Rom spline through p0 .. p3 at t between
   p1 and p2 (a cubic Hermite with tangents (p2 - p0) / 2, (p3 - p1) / 2);
   w 1 */
CsBlend SimpleCutSceneCamera_CatmullRom(SimpleCutSceneCamera *self, float t, CsPoint p0, CsPoint p1, CsPoint p2, CsPoint p3)
{
    const Vec4 &a = p0.v, &b = p1.v, &c = p2.v, &e = p3.v;
    float h10, h11, t2, t3, s, h00, h01;
    float cz, cy, bz, by;     /* set where the tangents read them (guessed wording) */
    Vec4 m1, m2;

    (void)self;
    t2 = t * t;
    t3 = t * t2;
    h00 = 1.0f + (2.0f * t3 - 3.0f * t2);
    h01 = -2.0f * t3 + 3.0f * t2;
    h10 = t + (t3 - 2.0f * t2);
    h11 = t3 - t2;
    CsTan(m1, c.x - a.x, (cy = c.y) - a.y, (cz = c.z) - a.z);
    CsTan(m2, e.x - b.x, e.y - (by = b.y), e.z - (bz = b.z));
    return CsBlend(h00, b.x, by, bz, h01, c.x, cy, cz, h10, m1, h11, m2);
}

/* 0x001af340 (128 B) the same for a number */
float SimpleCutSceneCamera_CatmullRomF(SimpleCutSceneCamera *self, float t, float p0, float p1,
                                       float p2, float p3)
{
    float m1, m2, t3, t2, h00, h01, h10, h11;

    m1 = 0.5f * (p2 - p0);
    m2 = 0.5f * (p3 - p1);
    t2 = t * t;
    t3 = t * t2;
    h00 = 1.0f + (2.0f * t3 - 3.0f * t2);
    h01 = -2.0f * t3 + 3.0f * t2;
    h10 = t + (t3 - 2.0f * t2);
    h11 = t3 - t2;

    (void)self;
    return (h10 * m1 + (h00 * p1 + h01 * p2)) + h11 * m2;
}

/* 0x001af3c0 (144 B) the whole track from its start (its end when
   reverse), offset by offset */
void SimpleCutSceneCamera_Start(SimpleCutSceneCamera *self, const Vec4 *offset)
{
    self->playing = 1;
    if (self->reverse == 1)
        self->time = (float)self->frameCount / self->fps;
    else
        self->time = 0.0f;
    self->startFrame = 0;
    self->endFrame = (s32)self->frameCount - 1;
    self->offset = s_origin;
    if (offset != NULL)
        self->offset = *offset;
    self->frame = 0;
}

/* 0x001af450 (116 B) the frames from .. to (backwards when to is below
   from), offset by offset */
void SimpleCutSceneCamera_StartRange(SimpleCutSceneCamera *self, s32 from, s32 to,
                                     const Vec4 *offset)
{
    self->playing = 1;
    if (from < to) {
        self->reverse = 0;
        self->time = (float)from / self->fps;
        self->startFrame = from;
        self->endFrame = to;
    } else {
        self->reverse = 1;
        self->time = (float)from / self->fps;
        self->startFrame = to;
        self->endFrame = from;
    }
    self->offset = s_origin;
    if (offset != NULL)
        self->offset = *offset;
}

/* n Vec3s from the heap, constructed (the original's new[]; inlined) */
static inline Vec3 *CutScene_NewVec3s(s32 n, s32 line)
{
    return (Vec3 *)__construct_new_array(Mem_Alloc(n * 12 + 0x10, kFile, line), (void *)Vec3_ctor, NULL,
                                         12, n);
}

/* 0x001af4d0 (1060 B) the track of file (made from its .vue first when
   missing), every position offset by offset; endFrame becomes the frame
   count (not the last frame, as the original). 0 without the file or with
   another version. */
int SimpleCutSceneCamera_Load(SimpleCutSceneCamera *self, const char *file, const Vec4 *offset)
{
    Vec4 off;
    char vue[0x110];
    Vec4 a;
    Vec4 b;
    Vec4 c;
    s32 header[3];
    s32 k;
    s32 i;
    s32 j;
    s32 perFrame;
    s64 f;
    char *dot;

    k = 0;
    off = s_origin;
    if (offset != NULL)
        off = *offset;
    SimpleCutSceneCamera_FreeTrack(self);
    if (!File_Exists(g_fileReader, file)) {
        strcpy(vue, file);
        {
            char *s;

            for (s = dot = vue; *dot++ != '\0';)          /* one past the NUL */
                ;
            do {
                dot--;
            } while (dot != s && *dot != '.');
        }
        dot = (*dot == '.') ? dot : NULL;
        if (dot != NULL)
            strcpy(dot, ".vue");
        else
            strcat(vue, ".vue");
        if (File_Exists(g_fileReader, vue))
            SimpleCutSceneCamera_ConvertVue(self, vue, file);
        else
            return 0;
    }
    f = (s64)File_Open(g_fileReader, file, "rb");
    Stream_Read(g_fileReader, f, header, 12, 1);
    if (header[0] != 2) {
        File_Close(g_fileReader, f);
        return 0;
    }
    {
        s32 n = header[1];

        perFrame = header[2];
        self->frameCount = n;
    }
    self->dirs = CutScene_NewVec3s((s32)self->frameCount, 422);
    self->ups = CutScene_NewVec3s((s32)self->frameCount, 423);
    self->positions = CutScene_NewVec3s((s32)self->frameCount, 424);
    self->fovs = (float *)Mem_Alloc((s32)self->frameCount * 4, kFile, 425);
    self->endFrame = (s32)self->frameCount;
    VU0_SET_DEFAULT(&a);   /* (vf0) */
    VU0_SET_DEFAULT(&b);
    VU0_SET_DEFAULT(&c);
    for (i = 0; (u64)i < (u64)self->frameCount; i++) {
        for (j = 0; j < perFrame; j++) {
            Stream_Read(g_fileReader, f, &a, 12, 1);
            Stream_Read(g_fileReader, f, &b, 12, 1);
            Stream_Read(g_fileReader, f, &c, 12, 1);
            Stream_Read(g_fileReader, f, &self->fovs[k], 4, 1);
            c.x += off.x;
            c.y += off.y;
            c.z += off.z;
            self->dirs[k] = *(Vec3 *)&a;
            self->ups[k] = *(Vec3 *)&b;
            self->positions[k] = *(Vec3 *)&c;
            k++;
        }
    }
    File_Close(g_fileReader, f);
    return 1;
}

/* 0x001af900 (20 B) */
Vec3 *Vec3_ctor(Vec3 *self)
{
    self->z = 0.0f;
    self->y = 0.0f;
    self->x = 0.0f;
    return self;
}

/* 0x001af920 (132 B) the track's arrays freed (the pointers kept, as the
   original) */
void SimpleCutSceneCamera_FreeTrack(SimpleCutSceneCamera *self)
{
    DeleteArray(self->dirs);
    DeleteArray(self->ups);
    DeleteArray(self->positions);
    if (self->fovs != NULL)
        Mem_FreeUntagged(self->fovs);
}

/* 0x001af9b0 (944 B) the "CAMERA" lines of vuePath (y and z swapped)
   written to outPath as a track of one record per frame */
void SimpleCutSceneCamera_ConvertVue(SimpleCutSceneCamera *self, const char *vuePath,
                                     const char *outPath)
{
    char line[0x100];
    s32 header[3];
    Vec4 *dirs;
    float *fovs;
    s64 in;
    s32 n;
    s32 i;
    u8 *p;
    Vec4 *ups;
    Vec4 *positions;
    u8 *buf;
    s32 size, k;

    (void)self;
    in = File_Open(g_fileReader, vuePath, "r");
    n = 0;
    while (File_Gets(g_fileReader, in, line, 0xff) != NULL) {
        if (strncasecmp(line, "CAMERA", 6) == 0)
            n++;
    }
    fovs = (float *)Mem_Alloc(n * 4, kFile, 487);
    dirs = (Vec4 *)__construct_new_array(Mem_Alloc(n * 16 + 0x10, kFile, 488), (void *)Vec4_ctor,
                                         NULL, 16, n);
    ups = (Vec4 *)__construct_new_array(Mem_Alloc(n * 16 + 0x10, kFile, 489), (void *)Vec4_ctor,
                                        NULL, 16, n);
    positions = (Vec4 *)__construct_new_array(Mem_Alloc(n * 16 + 0x10, kFile, 490),
                                              (void *)Vec4_ctor, NULL, 16, n);
    File_Seek(g_fileReader, in, 0, 0);
    k = 0;
    while (File_Gets(g_fileReader, in, line, 0xff) != NULL) {
        if (strncasecmp(line, "CAMERA", 6) != 0)
            continue;
        sscanf(line, "%*s%*s%*f%*f%*f%f%f%f%f%f%f%f%f%f%f", &dirs[k].x, &dirs[k].z, &dirs[k].y,
               &ups[k].x, &ups[k].z, &ups[k].y, &positions[k].x, &positions[k].z,
               &positions[k].y, &fovs[k]);
        k++;
    }
    File_Close(g_fileReader, in);

    in = File_Open(g_fileReader, outPath, "wb");
    header[0] = 2;
    header[1] = n;
    header[2] = 1;
    File_Write(g_fileReader, in, header, 12, 1);
    size = n * 40;
    buf = (u8 *)Mem_Alloc(size, kFile, 527);
    for (i = 0, p = buf; i < n; p += 40, i++) {
        memcpy(p, &dirs[i], 12);
        memcpy(p + 12, &ups[i], 12);
        memcpy(p + 24, &positions[i], 12);
        memcpy(p + 36, &fovs[i], 4);
    }
    File_Write(g_fileReader, in, buf, size, 1);
    File_Close(g_fileReader, in);
    if (buf != NULL)
        Mem_FreeUntagged(buf);
    if (fovs != NULL)
        Mem_FreeUntagged(fovs);
    DeleteArray(dirs);
    DeleteArray(ups);
    DeleteArray(positions);
}

/* 0x001afd60 (8 B) vtable slot 0 (Enter): nothing */
void SimpleCutSceneCamera_Enter(SimpleCutSceneCamera *self, const CameraState *from, s32 arg)
{
    (void)self;
    (void)from;
    (void)arg;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *CameraBehavior_typeinfo[2] = { "CameraBehavior", 0 };      /* 0x004231c8 */
static const void *SimpleCutSceneCamera_typeinfo_bases[] = { /* 0x004231d0 */
    (void *)CameraBehavior_typeinfo, 0, 0, 0,
};
static const void *SimpleCutSceneCamera_typeinfo[2] = { "SimpleCutSceneCamera", SimpleCutSceneCamera_typeinfo_bases }; /* 0x004231e0 */
void * CameraBehavior_Leave(struct CameraBehavior *, struct CameraState *);
void CameraBehavior_Update(struct CameraBehavior *);
void *SimpleCutSceneCamera_vtable[] = {       /* 0x00454710 */
    (void *)SimpleCutSceneCamera_typeinfo, 0, (void *)SimpleCutSceneCamera_Enter,
    (void *)CameraBehavior_Leave, (void *)CameraBehavior_Update, (void *)SimpleCutSceneCamera_GetView,
    (void *)SimpleCutSceneCamera_dtor,
};

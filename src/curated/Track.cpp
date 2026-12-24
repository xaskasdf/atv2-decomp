/* Track.cpp - curated reconstruction of TU "Track.cpp" (0x179330-0x17e62f,
 * asserts at 0x420888): TrackType (vtable 0x453420 : GameObject), the race
 * track read from a chunked file: a graph of segments, each a chain of
 * nodes with the track's edges, the lines laid along them, and three gates;
 * then the queries on it (nearest place, inside tests, shortest paths).
 * See curated/track.h. PSXTextureMapManager.cpp ends before it;
 * DataAccess.cpp follows at 0x17e630.
 *
 * Part 1 (0x179330-0x17b28f): ctor, Load (slot-less entry), dtor, Tick,
 * and Track_Read, the file's chunks.
 * Part 2 (0x17b290-0x17be7f): the nearest place on the track to a point
 * (over the graph, a segment, a ring of segments), the cell test and
 * SegmentHasNode. The graph walks take their stack from a pool
 * (Walk_Alloc/Walk_Free, inlined) and mark segments TRACKSEG_VISITED.
 * Part 3 (0x17be80-0x17cf0f): locating a point near a place (Locate), the
 * walk lists, PosBefore and the shortest way between two places.
 * Part 4 (0x17cf10-0x17e62f): looking ahead along the track, distances,
 * advancing along a path, the point and direction at a place, placing the
 * gates, Render3D (slot 16) with the debug drawing (its calls compiled
 * out), MarkReachable and the nearest place off the reached segments.
 *
 * Checked against the disassembly; 0x1795a0 is missing from the catalog.
 * This file replaces an older stub of the same name whose entries all
 * belonged to TextureMapManager.cpp and PSXTextureMapManager.cpp.
 */
#include "curated/vu0.h"
#include "curated/track.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/v4.h"
#include "curated/vec4_make.h"

/* a struct assigned through pointers of its own: both addresses are made before the load
   (inlined) */
template <class T> static inline void VAssign_(T *dst, const T *src)
{
    T *d = dst;
    const T *s = src;

    *d = *s;
}

extern float sqrtf(float x);                                                    /* sqrt.s */
extern void *Mem_Calloc(u32 count, u32 size, const char *file, int line);       /* 0x00103d80:
                                                                                   zeroed */
extern s64   File_Open(void *reader, const char *path, const char *mode);       /* FUN_00181c00:
                                                                                   -1 on failure */
extern void  File_Close(struct DataAccess *reader, s64 file);                                /* FUN_00181ac0 */
extern int   File_Eof(void *reader, s64 file);                                  /* FUN_001803b0 */

/* later in the TU */
int  Track_Read(Track *self, const char *path);
int  Track_FreeSegment(Track *self, TrackSegment *seg);
int  Track_FindNearest(Track *self, const Vec4 *point, TrackPos *pos, float *dist, s32 unused);
int  Track_ShortestPath(Track *self, const TrackPos *from, const TrackPos *to, TrackWalk **path,
                        float *dist, s32 skipExcluded);
int  Track_PlaceGate(Track *self, GateClass *gate);
int  Track_MarkReachable(Track *self, TrackSegment *start);

static const char kFile[] = "Track.cpp";

/* defined here (extern-only globals in this TU's part of the image: tools/... gen_globals) */
struct DataAccess * g_fileReader;                   /* 0x004975b0 */

#define FILE_ARG(f)             (f)
#define GO_SLOT_RELEASE         0x10    /* 2 */

/* the ground (x, z) length of v */
static inline void LengthXZ(const Vec4 *v, float *out)
{
    float z = v->z;
    float x = v->x;

    *out = SQRTF(x * x + z * z);
}

/* --------------------------------------------------------------- part 1 */

/* 0x00179330 (172 B) TrackType::TrackType */
Track *Track_ctor(Track *self, int active)
{
    GameObject_ctor(&self->base, active);
    self->base.vptr = TrackType_vtable;
    VU0_SET_DEFAULT(&self->origin);   /* Vec4() */
    self->segmentCount = 0;
    self->segments = NULL;
    self->start = NULL;
    self->field_34 = 200.0f;
    self->field_38 = 200.0f;
    self->field_60 = 100.0f;
    self->field_64 = 0.9f;
    self->field_68 = 1.5f;
    self->field_6c = 0.5f;
    self->flags = 0;
    self->gates[0] = NULL;
    self->gates[1] = NULL;
    self->gates[2] = NULL;
    self->walks = NULL;
    self->segLists = NULL;
    self->hits = NULL;
    self->mode = 3;
    self->nodeCount = 0;
    self->lineCount = 0;
    self->field_70 = 4.0f;
    return self;
}

/* 0x001793e0 (96 B) reads the track at path; the track, or NULL (it is
   released) */
Track *Track_Load(Track *self, const char *path, s32 mode)
{
    self->mode = mode;
    self->segmentCount = 0;
    self->segments = NULL;
    self->start = NULL;
    if (!Track_Read(self, path)) {
        VIRTUAL_CALL(self, base.vptr, GO_SLOT_RELEASE, s32 (*)(Track *))(self);
        return NULL;
    }
    GameObject_Self(&self->base);
    return self;
}

/* 0x00179440 (344 B) TrackType::~TrackType (vtable slot 0) */
Track *Track_dtor(Track *self, short flag)
{
    s32            i;
    TrackSegment **seg;

    if (self != NULL) {
        self->base.vptr = TrackType_vtable;
        if (self->gates[0] != NULL)
            VIRTUAL_CALL(self->gates[0], base.vptr, GO_SLOT_RELEASE, s32 (*)(GateClass *))(
                self->gates[0]);
        if (self->gates[1] != NULL)
            VIRTUAL_CALL(self->gates[1], base.vptr, GO_SLOT_RELEASE, s32 (*)(GateClass *))(
                self->gates[1]);
        if (self->gates[2] != NULL)
            VIRTUAL_CALL(self->gates[2], base.vptr, GO_SLOT_RELEASE, s32 (*)(GateClass *))(
                self->gates[2]);
        seg = self->segments;
        for (i = 0; i < self->segmentCount; i++) {
            if (*seg != NULL)
                Track_FreeSegment(self, *seg);
            seg++;
        }
        self->start = NULL;
        Mem_Free(self->segments, kFile, 82);
        Mem_Free(self->walks, kFile, 86);
        Mem_Free(self->segLists, kFile, 90);
        Mem_Free(self->hits, kFile, 94);
        GameObject_dtor(&self->base, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001795a0 (8 B, missing from the catalog) vtable slot 12 */
int Track_Tick(Track *self, float dt)
{
    return GameObject_Tick(&self->base, dt);
}

/* 0x001795b0 (196 B) a read gone wrong: the segments so far freed, the
   file closed; 0 when there was nothing to undo */
int Track_ReadFailed(Track *self, s64 file, TrackSegment **segments, s32 count)
{
    s32            i;
    TrackSegment **seg;

    if (file == -1 || segments == NULL)
        return 0;
    seg = segments;
    for (i = 0; i < count; i++) {
        if (*seg != NULL)
            Track_FreeSegment(self, *seg);
        seg++;
    }
    Mem_Free(segments, kFile, 194);
    File_Close(g_fileReader, file);
    return 1;
}

#define READ(dst)               Stream_Read(g_fileReader, FILE_ARG(file), (dst), 4, 1)
#define FAIL()                                                          \
    {                                                                \
        Track_ReadFailed(self, file, self->segments, self->segmentCount); \
        return 0;                                                       \
    } 

/* reads a gate's chunk: placed, scaled */
/* v's x, y and z scaled by s (inlined) */
static inline void Track_Scale3(Vec4 *v, float s)
{
    v->x *= s;
    v->y *= s;
    v->z *= s;
}

#define READ_GATE(gate, line)                                           \
    do {                                                                \
        mem = Mem_New(0x90, kFile, line);                               \
        if (mem != NULL)                                                \
            mem = GateClass_ctor((GateClass *)mem, 1);                  \
        gate = (GateClass *)mem;                                        \
        READ(&gate->pos.x);                                             \
        READ(&gate->pos.y);                                             \
        READ(&gate->pos.z);                                             \
        READ(&gate->dir.x);                                        \
        READ(&gate->dir.y);                                        \
        READ(&gate->dir.z);                                        \
        READ(&gate->size.x);                                            \
        READ(&gate->size.y);                                            \
        READ(&gate->size.z);                                            \
        READ(&gate->field_70);                                          \
        Track_Scale3(&gate->size, self->scale);                         \
        gate->field_70 *= self->scale;                                  \
        gate->pos.x = self->origin.x + gate->pos.x * self->scale;       \
        gate->pos.y *= self->scale;                                     \
        gate->pos.z = self->origin.z + gate->pos.z * self->scale;       \
        gate->field_30 = 3;                                             \
    } while (0)

/* 0x00179680 (7032 B) reads the track file: chunks, each a tag byte and
   4-byte values, until the end of the file. The counts come first (tag 1,
   which also sizes the three pools at ten entries per segment), then the
   segments with their nodes and lines, the links between segments (made
   pointers at the end), the gates (each placed on the track) and the
   tuning values. Positions are placed at origin and scaled. Last the lap's
   length is worked out (from the second gate, or the start). 1, or 0 (the
   segments freed) for a bad file */
int Track_Read(Track *self, const char *path)
{
    TrackNode    **nodeLink = NULL;
    TrackLine    **lineLink = NULL;
    TrackLine     *line = NULL;
    TrackLinePoint **pointLink = NULL;
    TrackLinePoint *point = NULL;
    TrackSegment **cur;
    Vec4           delta;
    s64            file;
    char           tag;
    s32            index, linkIndex, segIndex, linkTotal, i;
    u32            segFlags;
    float          f, len;
    TrackNode     *node;
    __typeof__(node) node2;
    TrackWalk     *walk;
    TrackSegList  *list;
    TrackHit      *hit;
    TrackPos       from, to;
    void          *mem;

    VU0_SET_DEFAULT(&delta);   /* Vec4() */
    file = File_Open(g_fileReader, path, "rb");
    if (file == -1)
        return 0;
    self->nodeCount = 0;
    Stream_Read(g_fileReader, file, &tag, 1, 1);
    cur = NULL;
    while (!File_Eof(g_fileReader, file)) {
        if (tag == 1) {
            READ(&self->segmentCount);
            if (self->segmentCount < 1) {
                File_Close(g_fileReader, file);
                return 0;
            }
            if ((self->segments = (TrackSegment **)Mem_Calloc(self->segmentCount, 4, kFile, 254)) == NULL) {
                File_Close(g_fileReader, file);
                return 0;
            }
            if ((self->walks = (TrackWalk *)Mem_Calloc(self->segmentCount * 10, 0x10, kFile, 262)) == NULL) {
                File_Close(g_fileReader, file);
                return 0;
            }
            self->freeWalks = self->walks;
            walk = self->walks;
            for (i = 0; i < self->segmentCount * 10 - 1; i++) {
                walk->next = walk + 1;
                walk++;
            }
            if ((self->segLists = (TrackSegList *)Mem_Calloc(self->segmentCount * 10, 0xc, kFile,
                                                        276)) == NULL) {
                File_Close(g_fileReader, file);
                return 0;
            }
            self->freeSegLists = self->segLists;
            list = self->segLists;
            for (i = 0; i < self->segmentCount * 10 - 1; i++) {
                list->next = list + 1;
                list++;
            }
            if ((self->hits = (TrackHit *)Mem_Calloc(self->segmentCount * 10, 0x10, kFile, 290)) == NULL) {
                File_Close(g_fileReader, file);
                return 0;
            }
            self->freeHits = self->hits;
            hit = self->hits;
            for (i = 0; i < self->segmentCount * 10 - 1; i++) {
                hit->next = hit + 1;
                hit++;
            }
        } else if (tag == 2) {
            READ(&self->origin.x);
        } else if (tag == 3) {
            READ(&self->origin.z);
        } else if (tag == 4) {
            READ(&self->scale);
        } else if (tag == ')') {
            READ(&self->flags);
        } else if (tag == 5) {                              /* a segment */
            READ(&index);
            if (index < 0 || index >= self->segmentCount)
                FAIL();
            cur = &self->segments[index];
            if ((*cur = (TrackSegment *)Mem_Calloc(1, 0x30, kFile, 332)) == NULL)
                FAIL();
            nodeLink = &(*cur)->nodes;
            lineLink = &(*cur)->lines;
        } else if (tag == 6) {
            if (*cur == NULL)
                FAIL();
            READ(&segFlags);
            (*cur)->flags = segFlags | 0xc1;
        } else if (tag == 7) {
            if (*cur == NULL)
                FAIL();
            READ(&f);                                       /* unused */
        } else if (tag == 0x18) {
            if (*cur == NULL)
                FAIL();
            READ(&(*cur)->field_c);
        } else if (tag == 8) {                              /* a node */
            if (*cur == NULL || nodeLink == NULL)
                FAIL();
            node = (TrackNode *)Mem_Calloc(1, 0x60, kFile, 378);
            if (node == NULL)
                FAIL();
            node->field_44 = -1.0f;
            node->prev = (*cur)->lastNode;
            *nodeLink = node;
            nodeLink = &node->next;
            (*cur)->lastNode = node;
            node->id = self->nodeCount;
            self->nodeCount++;
        } else if (tag == 0x17) {
            if (*cur == NULL || (*cur)->lastNode == NULL)
                FAIL();
            READ(&(*cur)->lastNode->field_4);
        } else if (tag == 9) {
            if (*cur == NULL || (*cur)->lastNode == NULL)
                FAIL();
            READ(&(*cur)->lastNode->center.x);
            READ(&(*cur)->lastNode->center.y);
            READ(&(*cur)->lastNode->center.z);
            (*cur)->lastNode->center.x =
                self->origin.x + (*cur)->lastNode->center.x * self->scale;
            (*cur)->lastNode->center.y = (*cur)->lastNode->center.y * self->scale;
            (*cur)->lastNode->center.z =
                self->origin.z + (*cur)->lastNode->center.z * self->scale;
            node2 = (*cur)->lastNode;
            if (node2->prev != NULL) {
                delta = Vec4Diff(node2->center, node2->prev->center);
                LengthXZ(&delta, &len);
                f = len;
                (*cur)->lastNode->prev->length = f;
                (*cur)->length = (*cur)->length + f;
            }
        } else if (tag == 10) {
            if (*cur == NULL || (*cur)->lastNode == NULL)
                FAIL();
            READ(&(*cur)->lastNode->edge[0].x);
            READ(&(*cur)->lastNode->edge[0].y);
            READ(&(*cur)->lastNode->edge[0].z);
            (*cur)->lastNode->edge[0].x =
                self->origin.x + (*cur)->lastNode->edge[0].x * self->scale;
            (*cur)->lastNode->edge[0].y = (*cur)->lastNode->edge[0].y * self->scale;
            (*cur)->lastNode->edge[0].z =
                self->origin.z + (*cur)->lastNode->edge[0].z * self->scale;
        } else if (tag == 11) {
            if (*cur == NULL || (*cur)->lastNode == NULL)
                FAIL();
            READ(&(*cur)->lastNode->edge[1].x);
            READ(&(*cur)->lastNode->edge[1].y);
            READ(&(*cur)->lastNode->edge[1].z);
            (*cur)->lastNode->edge[1].x =
                self->origin.x + (*cur)->lastNode->edge[1].x * self->scale;
            (*cur)->lastNode->edge[1].y = (*cur)->lastNode->edge[1].y * self->scale;
            (*cur)->lastNode->edge[1].z =
                self->origin.z + (*cur)->lastNode->edge[1].z * self->scale;
        } else if (tag == 12) {
            READ(&f);                                       /* unused */
        } else if (tag == 0x12) {
            if (*cur == NULL || (*cur)->lastNode == NULL)
                FAIL();
            READ(&(*cur)->lastNode->field_44);
        } else if (tag == 0x1a) {
            if (*cur == NULL || (*cur)->lastNode == NULL)
                FAIL();
            READ(&(*cur)->lastNode->field_48);
        } else if (tag == 0x1b) {
            if (*cur == NULL || (*cur)->lastNode == NULL)
                FAIL();
            READ(&(*cur)->lastNode->field_4c);
        } else if (tag == 0x1c) {
            if (*cur == NULL)
                FAIL();
            READ(&(*cur)->lineCount);
            if ((*cur)->lineCount < 0)
                FAIL();
            lineLink = &(*cur)->lines;
        } else if (tag == 0x1d) {                           /* a line */
            if ((line = (TrackLine *)Mem_Calloc(1, 0x24, kFile, 508)) == NULL)
                FAIL();
            pointLink = &line->points;
            line->id = self->lineCount;
            self->lineCount++;
            *lineLink = line;
            lineLink = &line->next;
        } else if (tag == '!') {
            if (line == NULL)
                FAIL();
            READ(&line->field_4);
        } else if (tag == 0x1e) {
            if (line == NULL)
                FAIL();
            READ(&line->field_c);
        } else if (tag == 0x1f) {
            if (line == NULL)
                FAIL();
            READ(&line->field_10);
        } else if (tag == ' ') {
            if (line == NULL)
                FAIL();
            READ(&line->field_8);
        } else if (tag == '"') {                            /* a point of the line */
            if (line == NULL)
                FAIL();
            if ((point = (TrackLinePoint *)Mem_Calloc(1, 0x40, kFile, 552)) == NULL)
                FAIL();
            *pointLink = point;
            pointLink = &point->next;
            point->prev = line->lastPoint;
            line->lastPoint = point;
        } else if (tag == '#') {
            if (point == NULL)
                FAIL();
            READ(&point->field_4);
        } else if (tag == '$') {
            if (point == NULL || line == NULL)
                FAIL();
            READ(&point->pos.x);
            READ(&point->pos.y);
            READ(&point->pos.z);
            point->pos.x = self->origin.x + point->pos.x * self->scale;
            point->pos.y = point->pos.y * self->scale;
            point->pos.z = self->origin.z + point->pos.z * self->scale;
            if (line->lastPoint->prev != NULL) {
                delta = Vec4Diff(line->lastPoint->pos, line->lastPoint->prev->pos);
                LengthXZ(&delta, &len);
                f = len;
                line->lastPoint->prev->length = f;
            }
        } else if (tag == '%') {
            if (point == NULL)
                FAIL();
            READ(&point->field_24);
        } else if (tag == '&') {
            if (point == NULL)
                FAIL();
            READ(&point->field_28);
        } else if (tag == 13) {                             /* the links */
            if (*cur == NULL)
                FAIL();
            READ(&linkTotal);
            if (linkTotal < 0)
                FAIL();
            (*cur)->linkCount = linkTotal;
            if (((*cur)->links = (TrackSegment **)Mem_Calloc(linkTotal, 4, kFile, 618)) == NULL)
                FAIL();
        } else if (tag == 14) {                             /* a link: its slot, a segment */
            if (*cur == NULL || (*cur)->links == NULL)
                FAIL();
            READ(&linkIndex);
            READ(&segIndex);
            if (linkIndex < 0 || linkIndex > linkTotal || segIndex < 0 ||
                self->segmentCount < segIndex)
                FAIL();
            (*cur)->links[linkIndex] = (TrackSegment *)segIndex;
        } else if (tag == 15) {
            READ_GATE(self->gates[0], 645);
        } else if (tag == 16) {
            READ_GATE(self->gates[1], 666);
        } else if (tag == 0x19) {
            READ_GATE(self->gates[2], 687);
        } else if (tag == 0x13) {
            READ(&self->field_60);
        } else if (tag == 0x14) {
            READ(&self->field_64);
        } else if (tag == 0x15) {
            READ(&self->field_68);
        } else if (tag == 0x16) {
            READ(&self->field_6c);
        } else if (tag == '(') {
            READ(&self->field_70);
        }
        Stream_Read(g_fileReader, file, &tag, 1, 1);
    }

    /* the links' indices become segments */
    cur = self->segments;
    for (index = 0; index < self->segmentCount; index++) {
        if (*cur != NULL && (*cur)->links != NULL) {
            for (linkIndex = 0; linkIndex < (*cur)->linkCount; linkIndex++) {
                TrackSegment **link = &(*cur)->links[linkIndex];

                if ((s32)*link >= 0 && (s32)*link < self->segmentCount)
                    *link = self->segments[(s32)*link];
            }
        }
        cur++;
    }
    self->start = self->segments[0];
    Track_MarkReachable(self, self->start);
    if (self->gates[0] != NULL) {
        self->gates[0]->field_74 = 150.0f;
        if (!Track_PlaceGate(self, self->gates[0]))
            Track_FindNearest(self, &self->gates[0]->pos, self->gates[0]->trackPos, NULL, 1);
    }
    if (self->gates[1] != NULL) {
        self->gates[1]->field_74 = 150.0f;
        if (!Track_PlaceGate(self, self->gates[1]))
            Track_FindNearest(self, &self->gates[1]->pos, self->gates[1]->trackPos, NULL, 1);
    }
    if (self->gates[2] != NULL) {
        self->gates[2]->field_74 = 150.0f;
        if (!Track_PlaceGate(self, self->gates[2]))
            Track_FindNearest(self, &self->gates[2]->pos, self->gates[2]->trackPos, NULL, 1);
    }
    if (self->gates[1] != NULL) {
        from.segment = self->gates[1]->trackPos->segment;
        from.node = self->gates[1]->trackPos->node;
        from.t = 1e-4f;
        to.segment = self->gates[1]->trackPos->segment;
        to.node = self->gates[1]->trackPos->node;
        to.t = 0.0f;
    } else {
        from.segment = self->start;
        from.node = self->start->nodes;
        from.t = 1e-4f;
        to.segment = from.segment;
        to.node = from.node;
        to.t = 0.0f;
    }
    Track_ShortestPath(self, &from, &to, NULL, &self->lapLength, 1);
    File_Close(g_fileReader, file);
    return 1;
}

#undef READ
#undef FAIL
#undef READ_GATE

/* 0x0017b200 (136 B) a segment and its nodes freed (its lines are not);
   1 */
int Track_FreeSegment(Track *self, TrackSegment *seg)
{
    TrackNode *node;

    if (seg == NULL)
        return 0;
    while ((node = seg->nodes) != NULL) {
        seg->nodes = node->next;
        Mem_Free(node, kFile, 1031);
    }
    if (seg->links != NULL)
        Mem_Free(seg->links, kFile, 1037);
    Mem_Free(seg, kFile, 1039);
    return 1;
}

/* --------------------------------------------------------------- part 2 */

float Track_Distance(Track *self, const TrackPos *from, const TrackPos *to, s32 skipExcluded);

/* a graph walk's entry from the pool into *out (NULL when it is empty) */
static inline void Walk_Alloc(Track *self, TrackWalk **out)
{
    *out = NULL;
    if (self->freeWalks != NULL) {
        *out = self->freeWalks;
        self->freeWalks = (*out)->next;
        (*out)->next = NULL;
    }
}

/* an entry back to the pool */
static inline void Walk_Free(Track *self, TrackWalk *w)
{
    if (w != NULL) {
        w->next = self->freeWalks;
        self->freeWalks = w;
    }
}

/* every segment's VISITED mark cleared after a walk */
static inline void ClearVisited(Track *self)
{
    s32            i;
    TrackSegment **seg = self->segments;

    for (i = 0; i < self->segmentCount; i++) {
        (*seg)->flags &= ~TRACKSEG_VISITED;
        seg++;
    }
}

static inline void Sqrt(float x, float *out)
{
    *out = SQRTF(x);
}

/* 0x0017b290 (1036 B) the place on the track nearest to point on the
   ground (x, z), over the segments reached from the start but not
   TRACKSEG_100 ones; its distance in dist. 0 without pos, start or a free
   walk entry (one running out midway leaves the marks set) */
int Track_FindNearest(Track *self, const Vec4 *point, TrackPos *pos, float *dist, s32 unused)
{
    Vec4 p;
    VEC4_COPY_CTOR(&p, point);
    float      best = -1.0f, d, t, dx, dz;
    TrackWalk *stack;
    TrackNode *node;
    TrackSegment *seg;
    s32        i, n;
    TrackSegment **links;
    TrackWalk *w, *e;

    if (pos == NULL)
        return 0;
    if (self->start == NULL)
        return 0;
    Walk_Alloc(self, &w);
    if (w == NULL)
        return 0;
    stack = w;
    stack->segment = self->start;
    while (stack != NULL) {
        seg = stack->segment;
        if (seg->flags & TRACKSEG_VISITED) {
            e = stack;
            stack = stack->next;
            Walk_Free(self, e);
            continue;
        }
        seg->flags |= TRACKSEG_VISITED;
        node = stack->segment->nodes;
        if (node != NULL && node->next == NULL) {       /* a single node */
            d = (p.z - node->center.z) * (p.z - node->center.z) +
                (p.x - node->center.x) * (p.x - node->center.x);
            if (d < best || best < 0.0f) {
                best = d;
                pos->segment = stack->segment;
                pos->node = node;
                pos->t = 0.0f;
            }
        }
        for (; node != NULL && node->next != NULL; node = node->next) {
            TrackNode *next = node->next;
            dx = next->center.x - node->center.x;
            dz = next->center.z - node->center.z;
            if (dx != 0.0f || dz != 0.0f) {
                float px = p.x - node->center.x;
                float pz = p.z - node->center.z;
                float num = dx * px;

                pz = dz * pz;
                pz = num + pz;
                t = pz / (dz * dz + dx * dx);
            } else
                t = 0.0f;
            if (!(t <= 1.0f)) {
                t = 1.0f;
            } else {
                if (t < 0.0f)
                    t = 0.0f;
            }
            if (t == 1.0f)
                d = (p.z - next->center.z) * (p.z - next->center.z) +
                    (p.x - next->center.x) * (p.x - next->center.x);
            else if (t == 0.0f)
                d = (p.z - node->center.z) * (p.z - node->center.z) + (p.x - node->center.x) * (p.x - node->center.x);
            else
                d = ((p.z - node->center.z) - dz * t) * ((p.z - node->center.z) - dz * t) +
                    ((p.x - node->center.x) - dx * t) * ((p.x - node->center.x) - dx * t);
            if (d < best || best < 0.0f) {
                best = d;
                pos->segment = stack->segment;
                pos->node = node;
                pos->t = t;
            }
        }
        n = stack->segment->linkCount;
        links = stack->segment->links;
        for (i = 0; i < n; i++) {
            if (!(links[i]->flags & TRACKSEG_VISITED) && !(links[i]->flags & TRACKSEG_100)) {
                Walk_Alloc(self, &w);
                if (w == NULL)
                    return 0;
                w->segment = links[i];
                w->next = stack;
                stack = w;
            }
        }
    }
    {
        TrackSegment **seg = self->segments;

        for (i = 0; i < self->segmentCount; i++) {
            (*seg)->flags &= ~TRACKSEG_VISITED;
            seg++;
        }
    }
    if (dist != NULL) {
        if (!(best <= 0.0f)) {
            float d2;

            Sqrt(best, &d2);
            *dist = d2;
        } else if (best == 0.0f) {
            *dist = 0.0f;
        }
    }
    return 1;
}

/* 0x0017b6a0 (804 B) the place on seg nearest to point, into out, its
   distance in dist. From another place the search stops once the way
   along seg passes field_34; on from's own segment it starts at from's
   node (going round once when seg links to itself). 0 without seg or out,
   or for a TRACKSEG_100 segment with skipExcluded */
int Track_NearestOnSegment(Track *self, const TrackPos *from, const Vec4 *point,
                           TrackSegment *seg, TrackPos *out, float *dist, s32 skipExcluded)
{
    Vec4 p;
    s32 nl;
    VEC4_COPY_CTOR(&p, point);
    float      best = -1.0f, along = 0.0f, dx, dz, px, pz, d, t;
    TrackNode *node;
    s32        wrap = 0, i;
    TrackPos   tmp;

    if (seg == NULL || out == NULL || ((seg->flags & TRACKSEG_100) && skipExcluded))
        return 0;
    out->segment = seg;
    tmp.segment = seg;
    tmp.node = seg->nodes;
    tmp.t = 0.0f;
    if (from != NULL) {
        if (from->segment == seg) {
            node = from->node;
            {
                TrackSegment **links = seg->links;

                for (i = 0; i < (nl = seg->linkCount); i++) {
                    if (links[i] == seg) {
                        wrap = 1;
                        i = nl;
                    }
                }
            }
        } else {
            node = seg->nodes;
            along = Track_Distance(self, from, &tmp, skipExcluded);
        }
    } else {
        node = seg->nodes;
    }
    if (node != NULL && node->next == NULL) {               /* a single node */
        out->node = node;
        out->t = 0.0f;
        if (dist != NULL) {
            {
                float px1 = p.x - node->center.x;
                float pz1 = p.z - node->center.z;

                float d1;

                Sqrt(px1 * px1 + pz1 * pz1, &d1);
                *dist = d1;
            }
        }
        return 1;
    }
    while (node != NULL && node->next != NULL && (from == NULL || along < self->field_34)) {
        dx = node->next->center.x - node->center.x;
        dz = node->next->center.z - node->center.z;
        px = p.x - node->center.x;
        pz = p.z - node->center.z;
        t = (dx * px + dz * pz) / (node->length * node->length);
        if (!(t <= 1.0f))
            t = 1.0f;
        else if (t < 0.0f)
            t = 0.0f;
        d = (pz - dz * t) * (pz - dz * t) + (px - dx * t) * (px - dx * t);
        if (d < best || best < 0.0f) {
            tmp.node = node;
            tmp.t = t;
            out->node = node;
            best = d;
            out->t = t;
        }
        along += node->length;
        node = node->next;
        if (wrap && (node == NULL || node->next == NULL)) {
            node = seg->nodes;
            wrap = 0;
        }
    }
    if (dist != NULL) {
        if (!(best <= 0.0f))
        {
            float d2;

            Sqrt(best, &d2);
            *dist = d2;
        }
    else
        {
            *dist = 0.0f;
        }
    }
    return 1;
}

/* 0x0017b9d0 (384 B) the nearest place to point over a ring of segments
   (TrackWalk entries, the last linking back to the first), skipping
   TRACKSEG_100 ones with skipExcluded; 0 for no ring or a failed search */
int Track_NearestInRing(Track *self, TrackWalk *ring, const TrackPos *from, const Vec4 *point,
                        TrackPos *out, float *dist, s32 skipExcluded)
{
    Vec4 p;
    VEC4_COPY_SQ(&p, point);
    float      best = -1.0f, d;
    TrackPos   pos, bestPos;
    TrackWalk *w;

    if (ring == NULL)
        return 0;
    for (w = ring; w != NULL; ) {
        if (!skipExcluded || !(w->segment->flags & TRACKSEG_100)) {
            if (!Track_NearestOnSegment(self, from, &p, w->segment, &pos, &d, skipExcluded))
                return 0;
            if (best == -1.0f || d < best) {
                bestPos.segment = pos.segment;
                best = d;
                bestPos.node = pos.node;
                bestPos.t = pos.t;
            }
        }
        if (w->next == ring)
            w = NULL;
        else
            w = w->next;
    }
    if (out != NULL) {
        out->segment = bestPos.segment;
        out->node = bestPos.node;
        out->t = bestPos.t;
    }
    if (dist != NULL)
        *dist = best;
    return 1;
}

/* edge p -> q crosses the line x = px below pz (a ray cast towards +z) */
static inline int EdgeBelow(const Vec4 *p, const Vec4 *q, float px, float pz)
{
    float dx = q->x - p->x, s = dx * (px - p->x);

    if (!(s >= 0.0f && s < dx * dx && p->z + (s / (dx * dx)) * (q->z - p->z) < pz))
        return 0;
    return 1;
}

/* the edge P -> Q crosses the line x = point.x below point.z: inside flips (a ray cast towards +z;
   written out per edge) */
#define EDGE_FLIP(P, Q) \
    { \
        float dx_ = (Q)->x - (P)->x, s_ = dx_ * (point.v.x - (P)->x); \
        if (s_ >= 0.0f && s_ < dx_ * dx_ && (P)->z + (s_ / (dx_ * dx_)) * ((Q)->z - (P)->z) < point.v.z) \
            inside = 1 - inside; \
    }

/* 0x0017bb50 (740 B) point (x, z) lies in the cell between nodes a and b:
   the hexagon a.edge0, b.edge0, b.center, b.edge1, a.edge1, a.center, by
   the parity of the edges crossed */
int Track_InsideCell(Track *self, TrackPoint point, TrackNode *a, TrackNode *b)
{
    int        inside = 0;

    static u32 s_unused = 0xffffffff;                       /* 0x004975a0, guarded */

    (void)s_unused;
    EDGE_FLIP(&a->edge[0], &b->edge[0]);
    EDGE_FLIP(&b->edge[0], &b->center);
    EDGE_FLIP(&b->center, &b->edge[1]);
    EDGE_FLIP(&b->edge[1], &a->edge[1]);
    EDGE_FLIP(&a->edge[1], &a->center);
    EDGE_FLIP(&a->center, &a->edge[0]);
    return inside;
}

/* 0x0017be40 (52 B) node is one of seg's */
int Track_SegmentHasNode(Track *self, TrackNode *node, TrackSegment *seg)
{
    TrackNode *n;

    for (n = seg->nodes; n != NULL; n = n->next) {
        if (n == node)
            return 1;
    }
    return 0;
}

/* --------------------------------------------------------------- part 3 */

int  Track_PlaceOf(Track *self, TrackPos *pos, Vec4 *out);
int  Track_PosBefore(Track *self, const TrackPos *a, const TrackPos *b);
int  Track_FreeWalkList(Track *self, TrackWalk **list, s32 force);

static inline TrackHit *Hit_Alloc(Track *self)
{
    TrackHit *h = self->freeHits, *r = NULL;

    if (h != NULL) {
        self->freeHits = h->next;
        h->next = NULL;
        r = h;
    }
    return r;
}

static inline TrackSegList *SegList_Alloc(Track *self)
{
    TrackSegList *l = self->freeSegLists, *r = NULL;

    if (l != NULL) {
        self->freeSegLists = l->next;
        l->next = NULL;
        r = l;
    }
    return r;
}

/* a hit in range taken into out: with flags bit 1, unless it is behind
   the way along so far, the hit whose way along from ref (fwd, or -back
   when that is no further) is kept; otherwise the hit nearest the point */
static inline void TakeHit(Track *self, const Vec4 *p, TrackHit *h, float fwd, float back,
                    TrackPos *out, float *along, float *best, Vec4 *at)
{
    float d;

    if (!(!(self->flags & 2) || (fwd <= *along && -back <= *along)))
        {
        out->segment = h->pos.segment;
        out->node = h->pos.node;
        out->t = h->pos.t;
        if (!(fwd <= *along))
            *along = fwd;
        else
            *along = -back;
    }
    else
        {
        Track_PlaceOf(self, &h->pos, at);
        d = (p->z - at->z) * (p->z - at->z) + (p->x - at->x) * (p->x - at->x);
        if (d < *best) {
            *best = d;
            *along = fwd;
            out->segment = h->pos.segment;
            out->node = h->pos.node;
            out->t = h->pos.t;
        }
    }
}

/* 0x0017be80 (2564 B) where on the track point is, near ref: every cell
   (node to next) holding it, over the segments neither UNREACHED nor
   TRACKSEG_100, is a hit; a hit at most ahead along from ref (or behind
   it), or on one of the segments of ring that leads to it, is taken (see
   TakeHit) and its way along from ref kept in along. Failing that a hit
   on a segment one link before ref's within -field_38 .. field_34 is
   taken (2). With ahead or behind negative the first hit is taken. 1 or
   2 when found, 0 (also when the hit pool runs out) */
int Track_Locate(Track *self, float ahead, float behind, const Vec4 *point, const TrackPos *ref,
                 TrackWalk *ring, TrackPos *out, float *along)
{
    Vec4          p;
    VEC4_COPY_SQ(&p, point);
    Vec4          at;
    Vec4          spare;
    TrackPos      r = *ref, tmp;
    TrackHit     *hits = NULL, *h, *hit;
    s32           i;
    TrackSegList *into, *l;
    s32           j;
    TrackSegment **seg;
    TrackNode    *node;
    TrackSegment *s, **link;
    TrackNode    *next;
    TrackWalk    *w;
    s32           found = 0, n;
    float         fwd, back, way, best = 1000000.0f, d, dz, dx, px, pz, t;

    VU0_SET_DEFAULT(&at);   /* Vec4() */
    into = NULL;
    VU0_SET_DEFAULT(&spare);
    {
        static u32 s_unused = 0xffffffff;                   /* 0x004975a8, guarded */

        (void)s_unused;
    }
    if (out != NULL) {
        way = -behind;
        out->segment = r.segment;
        out->node = r.node;
        out->t = r.t;
    }

    /* the hits: cells holding the point */
    seg = self->segments;
    for (i = 0; i < self->segmentCount; i++) {
        s = *seg;
        if (!(s->flags & (TRACKSEG_UNREACHED | TRACKSEG_100))) {
            for (node = s->nodes; node != NULL && node->next != NULL; node = node->next) {
                next = node->next;
                dx = node->center.x - p.x;
                dz = node->center.z - p.z;
                d = node->length + (ahead + behind);
                if (dx * dx + dz * dz < d * d &&
                    Track_InsideCell(self, *(const TrackPoint *)&p, node, next)) {
                    dx = next->center.x - node->center.x;
                    dz = next->center.z - node->center.z;
                    px = p.x - node->center.x;
                    pz = p.z - node->center.z;
                    if (dx != 0.0f || dz != 0.0f) {
                        /* the first product in its own local, the second and the squared
                           length back into pz: the original's order of the two products
                           and its unfused sum (see CLAUDE.md, s36 sixth round) */
                        float num = dx * px;

                        pz = dz * pz;
                        num = num + pz;
                        pz = dz * dz + dx * dx;
                        t = num / pz;
                    } else {
                        t = 0.0f;
                    }
                    if (!(t <= 1.0f))
                        t = 1.0f;
                    else if (t < 0.0f)
                        t = 0.0f;
                    TrackHit *q = self->freeHits, *r = NULL;

                    if (q != NULL) {
                        self->freeHits = q->next;
                        q->next = NULL;
                        r = q;
                    }
                    hit = r;
                    if (hit == NULL)
                        return 0;
                    hit->pos.segment = s;
                    hit->pos.node = node;
                    hit->pos.t = t;
                    hit->next = hits;
                    hits = hit;
                }
            }
        }
        seg++;
    }

    /* hits in range of ref */
    for (h = hits; h != NULL; h = h->next) {
        if (ahead < 0.0f || behind < 0.0f) {
            if (!found && out != NULL) {
                out->segment = h->pos.segment;
                out->node = h->pos.node;
                out->t = h->pos.t;
            }
            found = 1;
        }
        if (found && out == NULL)
            continue;
        fwd = Track_Distance(self, &r, &h->pos, 1);
        back = Track_Distance(self, &h->pos, &r, 1);
        if ((!(fwd < 0.0f) && fwd <= ahead) || (!(back < 0.0f) && back <= behind)) {
            found = 1;
            if (out != NULL)
                TakeHit(self, &p, h, fwd, back, out, &way, &best, &at);
        }
        for (w = ring; !found && w != NULL; w = w->next) {
            s = w->segment;
            tmp.segment = s;
            tmp.node = s->nodes;
            tmp.t = 0.0f;
            fwd = Track_Distance(self, &tmp, &h->pos, 1);
            back = Track_Distance(self, &tmp, &r, 1);
            if (Track_SegmentHasNode(self, h->pos.node, s) &&
                (!Track_SegmentHasNode(self, r.node, s) ||
                 (!(fwd < 0.0f) && !(back < 0.0f) && fwd < back))) {
                found = 1;
                if (out != NULL)
                    TakeHit(self, &p, h, fwd, back, out, &way, &best, &at);
            }
            if ((!(fwd < 0.0f) && fwd <= ahead) || (!(back < 0.0f) && back <= behind)) {
                found = 1;
                if (out != NULL)
                    TakeHit(self, &p, h, fwd, back, out, &way, &best, &at);
            }
        }
    }

    /* else a hit one link before ref's segment */
    if (!found) {
        if (hits != NULL) {
            seg = self->segments;
            for (i = 0; i < self->segmentCount; i++) {
                n = (*seg)->linkCount;
                link = (*seg)->links;
                for (j = 0; j < n; j++) {
                    if (*link == r.segment && !((*link)->flags & TRACKSEG_100)) {
                        l = SegList_Alloc(self);
                        if (l != NULL) {
                            l->segment = *seg;
                            l->next = into;
                            into = l;
                        }
                    }
                    link++;
                }
                seg++;
            }
        }
        for (h = hits; h != NULL; h = h->next) {
            if (h->pos.segment == r.segment)
                continue;
            for (l = into; !found && l != NULL; l = l->next) {
                n = l->segment->linkCount;
                link = l->segment->links;
                for (j = 0; j < n; j++) {
                    if (*link == h->pos.segment && !((*link)->flags & TRACKSEG_100)) {
                        tmp.segment = l->segment;
                        tmp.node = l->segment->lastNode;
                        tmp.t = 0.0f;
                        fwd = Track_Distance(self, &tmp, &h->pos, 1);
                        back = Track_Distance(self, &tmp, &r, 1);
                        d = fwd - back;
                        if (d <= self->field_34 && !(d < -self->field_38)) {
                            way = d;
                            found = 2;
                            out->segment = h->pos.segment;
                            out->node = h->pos.node;
                            out->t = h->pos.t;
                        }
                    }
                    link++;
                }
            }
        }
    }

    while (hits != NULL) {
        hit = hits;
        hits = hit->next;
        if (hit != NULL) {
            hit->next = self->freeHits;
            self->freeHits = hit;
        }
    }
    if (found && along != NULL)
        *along = way;
    while (into != NULL) {
        l = into;
        into = l->next;
        l->next = self->freeSegLists;
        self->freeSegLists = l;
    }
    return found;
}

/* 0x0017c890 (168 B) a walk list emptied into the pool; its segments not
   from the file (no TRACKSEG_FILE), or all with force, freed */
int Track_FreeWalkList(Track *self, TrackWalk **list, s32 force)
{
    TrackWalk *w;

    if (list == NULL)
        return 0;
    while ((w = *list) != NULL) {
        if (w->segment != NULL && (!(w->segment->flags & TRACKSEG_FILE) || force))
            Track_FreeSegment(self, w->segment);
        *list = (*list)->next;
        Walk_Free(self, w);
    }
    return 1;
}

/* 0x0017c940 (192 B) a is no further along than b on the same segment */
int Track_PosBefore(Track *self, const TrackPos *a, const TrackPos *b)
{
    TrackPos   pa = *a, pb = *b;
    TrackNode *n;

    if (pa.segment != pb.segment)
        return 0;
    if (pa.node == pb.node) {
        if (pa.t <= pb.t)
            return 1;
        return 0;
    }
    for (n = pa.node; n != NULL; n = n->next) {
        if (n == pb.node)
            return 1;
    }
    return 0;
}

/* 0x0017ca00 (1296 B) the shortest way along the track from from to to:
   its length in dist and its segments (from's .. to's, TrackWalk
   entries) in path. A walk from from's segment that does not enter to's
   one; leaving a segment it takes the nearest of its links (pathDist,
   pathNext) plus its own length; to's segment counts from its start to
   to. TRACKSEG_100 segments are left out with skipExcluded (-1 when from
   or to is on one). 1, or 0 when the pool runs out (the lists freed) */
int Track_ShortestPath(Track *self, const TrackPos *from, const TrackPos *to, TrackWalk **path,
                       float *dist, s32 skipExcluded)
{
    TrackPos      a = *from, b = *to, tmp;
    TrackWalk    *stack = NULL, *top, *w, **link;
    TrackSegment *seg, *s;
    float         fromToEnd;
    s32           i, n;
    TrackSegment **links;

    if (skipExcluded && ((a.segment->flags & TRACKSEG_100) || (b.segment->flags & TRACKSEG_100)))
        return -1;
    if (a.segment == b.segment && Track_PosBefore(self, &a, &b)) {
        if (path != NULL) {
            TrackWalk *p;

            Walk_Alloc(self, &p);
            if ((*path = p) == NULL)
                return 0;
            (*path)->segment = b.segment;
        }
        if (dist != NULL)
            *dist = Track_Distance(self, &a, &b, skipExcluded);
        return 1;
    }
    tmp.segment = a.segment;
    tmp.node = a.segment->lastNode;
    tmp.t = 1.0f;
    fromToEnd = Track_Distance(self, &a, &tmp, skipExcluded);
    tmp.segment = b.segment;
    tmp.node = b.segment->nodes;
    tmp.t = 0.0f;
    b.segment->pathDist = Track_Distance(self, &tmp, &b, skipExcluded);
    Walk_Alloc(self, &w);
    if (w == NULL) {
        Track_FreeWalkList(self, &stack, 0);
        Track_FreeWalkList(self, path, 0);
        return 0;
    }
    w->segment = a.segment;
    w->next = stack;
    stack = w;
    while (stack != NULL) {
        top = stack;
        seg = top->segment;
        if (seg->flags & TRACKSEG_VISITED) {               /* leaving it */
            stack = top->next;
            links = seg->links;
            n = seg->linkCount;
            seg->pathNext = NULL;
            for (i = 0; i < n; i++, links++) {
                if ((seg->pathNext == NULL || (*links)->pathDist < seg->pathDist) &&
                    (!skipExcluded || !((*links)->flags & TRACKSEG_100))) {
                    seg->pathDist = (*links)->pathDist;
                    seg->pathNext = *links;
                }
            }
            if (stack == NULL) {                            /* from's segment */
                seg->pathDist = seg->pathDist + fromToEnd;
                if (dist != NULL)
                    *dist = seg->pathDist;
                if (path != NULL) {
                    link = path;
                    for (s = seg; s->pathNext != b.segment; s = s->pathNext) {
                        Walk_Alloc(self, &w);
                        if (w == NULL) {
                            Track_FreeWalkList(self, &stack, 0);
                            Track_FreeWalkList(self, path, 0);
                            return 0;
                        }
                        w->segment = s;
                        *link = w;
                        link = &w->next;
                    }
                    Walk_Alloc(self, &w);
                    if (w == NULL) {
                        Track_FreeWalkList(self, &stack, 0);
                        Track_FreeWalkList(self, path, 0);
                        return 0;
                    }
                    w->segment = s->pathNext;
                    *link = w;
                }
            } else {
                seg->pathDist += seg->length;
            }
            Walk_Free(self, top);
        } else {                                            /* entering it */
            seg->flags |= TRACKSEG_VISITED;
            n = seg->linkCount;
            links = seg->links;
            for (i = 0; i < n; i++) {
                if (!(links[i]->flags & TRACKSEG_VISITED) && links[i] != b.segment &&
                    (!skipExcluded || !(links[i]->flags & TRACKSEG_100))) {
                    Walk_Alloc(self, &w);
                    if (w == NULL) {
                        Track_FreeWalkList(self, &stack, 0);
                        Track_FreeWalkList(self, path, 0);
                        return 0;
                    }
                    w->segment = links[i];
                    w->next = stack;
                    stack = w;
                }
            }
        }
    }
    ClearVisited(self);
    return 1;
}

/* --------------------------------------------------------------- part 4 */

extern float fabsf(float x);                                                    /* abs.s */
extern int   Segment_Intersect2D(float ax, float az, float adx, float adz, float bx, float bz,
                                 float bdx, float bdz, float *sa,
                                 float *sb);                                    /* FUN_0012b6d0 */

static inline void Fabs(float x, float *out)
{
    *out = FABSF(x);
}

/* the same, the entry taken straight from the pool field (inlined) */
static inline TrackWalk *Walk_Take(Track *self)
{
    TrackWalk *r = NULL;

    if (self->freeWalks != NULL) {
        r = self->freeWalks;
        self->freeWalks = r->next;
        r->next = NULL;
    }
    return r;
}

/* 0x0017cf10 (1200 B) the place dist along the track from from, choosing
   at each segment end: on a TRACKSEG_BY_VALUE segment the link whose
   field_c is nearest target, on a TRACKSEG_RANDOM one a link picked by the
   next of ten random values (random, cycled), else by mode (3 the
   shortest, 2 the shortest without TRACKSEG_40, 1 the longest; 0x40 ones
   always by length too). The place goes to out, and the nearest place to
   point over the segments passed to outNear. 0 when a pool runs out or
   the way ends. The place from and the point come by value (the function
   copies them in) */
int Track_LookAhead(Track *self, float dist, float target, TrackPos from, TrackPos *out,
                    TrackPoint point, TrackPos *outNear, const float *random)
{
    TrackPos      tmp;
    TrackWalk    *list = NULL, **link, *w;
    float         along, len, best, d, r;
    s32           idx = 0, i, n;
    TrackSegment *seg, *pick, **links;

    if (out == NULL || outNear == NULL)
        return 0;
    link = &list;
    tmp.segment = from.segment;
    tmp.node = from.segment->lastNode->prev;
    tmp.t = 1.0f;
    len = Track_Distance(self, &from, &tmp, 0);
    along = len;
    tmp.segment = from.segment;
    tmp.t = from.t;
    tmp.node = from.node;
    w = Walk_Take(self);
    if (w == NULL) {
        Track_FreeWalkList(self, &list, 0);
        return 0;
    }
    w->segment = from.segment;
    *link = w;
    link = &w->next;
    while (along < dist) {
        TrackSegment *pick;

        seg = tmp.segment;
        if (seg->flags & TRACKSEG_BY_VALUE) {
            n = seg->linkCount;
            links = seg->links;
            best = -1.0f;
            pick = links[0];
            for (i = 0; i < n; links++, i++) {
                Fabs((*links)->field_c - target, &d);
                if (d < best || best == -1.0f) {
                    pick = *links;
                    best = d;
                }
            }
            tmp.segment = pick;
        } else if (seg->flags & TRACKSEG_RANDOM) {
            {
                s32 k = (s32)((float)seg->linkCount * random[idx++]);

                links = seg->links;
                if (idx > 9)
                    idx = 0;
                tmp.segment = links[k];
            }
        } else {
            n = seg->linkCount;
            links = seg->links;
            best = -1.0f;
            pick = links[0];
            for (i = 0; i < n; links++, i++) {
                d = (*links)->length;
                if (self->mode == 3) {
                    if (d < best || best == -1.0f) {
                        pick = *links;
                        best = d;
                    }
                } else if (self->mode == 2 && !((*links)->flags & TRACKSEG_40)) {
                    if (d < best || best == -1.0f) {
                        pick = *links;
                        best = d;
                    }
                } else if (self->mode == 1 || ((*links)->flags & TRACKSEG_40)) {
                    if (!(d <= best) || best == -1.0f) {
                        pick = *links;
                        best = d;
                    }
                }
            }
            tmp.segment = pick;
        }
        tmp.node = tmp.segment->nodes;
        tmp.t = 0.0f;
        len = tmp.segment->length;
        w = Walk_Take(self);
        if (w == NULL) {
            Track_FreeWalkList(self, &list, 0);
            return 0;
        }
        along += len;
        w->segment = tmp.segment;
        *link = w;
        link = &w->next;
    }
    along -= len;
    while (along < dist) {
        along += (1.0f - tmp.t) * tmp.node->length;
        if (along < dist) {
            tmp.node = tmp.node->next;
            tmp.t = 0.0f;
            if (tmp.node == NULL) {
                Track_FreeWalkList(self, &list, 0);
                return 0;
            }
        }
    }
    out->segment = tmp.segment;
    out->node = tmp.node;
    out->t = (tmp.node->length + (dist - along)) / tmp.node->length;
    if (!Track_NearestInRing(self, list, &from, &point.v, outNear, NULL, 0)) {
        Track_FreeWalkList(self, &list, 0);
        return 0;
    }
    Track_FreeWalkList(self, &list, 0);
    return 1;
}

/* 0x0017d3c0 (392 B) the way along the track from from to to: along one
   segment directly when to is ahead on it, else by ShortestPath (0 when
   that fails). -1 when an end is on a TRACKSEG_100 segment with
   skipExcluded */
float Track_Distance(Track *self, const TrackPos *from, const TrackPos *to, s32 skipExcluded)
{
    TrackPos   a = *from, b = *to;
    float      d = 0.0f;
    TrackNode *n;

    if (skipExcluded && ((a.segment->flags & TRACKSEG_100) || (b.segment->flags & TRACKSEG_100)))
        return -1.0f;
    if (a.segment == b.segment) {
        if (a.node == b.node) {
        if (a.t <= b.t)
            return a.node->length * (b.t - a.t);
        Track_ShortestPath(self, &a, &b, NULL, &d, skipExcluded);
        return d;
    }
    for (n = a.node; n != NULL && n != b.node; n = n->next)
        d += n->length;
    if (n == NULL) {
        Track_ShortestPath(self, &a, &b, NULL, &d, skipExcluded);
        return d;
    }
    d += b.t * b.node->length - a.t * a.node->length;
    return d;
    }
    Track_ShortestPath(self, &a, &b, NULL, &d, skipExcluded);
        return d;
}

/* 0x0017d550 (700 B) the place dist further along a path (TrackWalk list
   whose first entry is from's segment), forwards (dir bit 1 clear) or
   back; a segment entered the other way round (walk flags bit 1) is gone
   through backwards. Whole cells are counted on stepping into them; at
   the path's end it stops. 0 without a path or off its first segment */
int Track_Advance(Track *self, float dist, const TrackPos *from, TrackPos *out, TrackWalk **path,
                  s8 dir)
{
    TrackPos      f = *from;
    TrackWalk    *w;
    TrackSegment *seg;
    TrackNode    *node;
    float         t, along;
    s32           back;

    if (path == NULL || (w = *path) == NULL)
        return 0;
    if (f.segment != w->segment)
        return 0;
    seg = f.segment;
    node = f.node;
    t = f.t;
    if (0.0f < dist) {
        back = dir;
        back &= 2;
        along = 0.0f;
        do {
            if (!((!(*(s8 *)&w->flags & 2) || back) && ((*(s8 *)&w->flags & 2) || !back)))
        {                                                      /* backwards */
                if (t == 0.0f) {
                    if (node->prev == NULL)
        {
                        w = back ? w->prev : w->next;
                        if (w != NULL) {
                            seg = w->segment;
                            if (!((!(*(s8 *)&w->flags & 2) || back) && ((*(s8 *)&w->flags & 2) || !back)))
        node = seg->lastNode;
    else
        node = seg->nodes;
                            along += node->length;
                        } else {
                            along = dist;
                        }
                    }
    else
        {
                        node = node->prev;
                        along += node->length;
                    }
                } else {
                    along += node->length * t;
                    t = 0.0f;
                }
                if (!(along <= dist) && node->length != 0.0f)
                    t = (along - dist) / node->length;
            }
    else
        {   /* forwards */
                if (t == 1.0f) {
                    if (node->next == NULL)
        {
                        w = back ? w->prev : w->next;
                        if (w != NULL) {
                            seg = w->segment;
                            if (!((!(*(s8 *)&w->flags & 2) || back) && ((*(s8 *)&w->flags & 2) || !back)))
        node = seg->lastNode;
    else
        node = seg->nodes;
                            along += node->length;
                        } else {
                            along = dist;
                        }
                    }
    else
        {
                        node = node->next;
                        along += node->length;
                    }
                } else {
                    along += node->length * (1.0f - t);
                    t = 1.0f;
                }
                if (!(along <= dist) && node->length != 0.0f)
                    t = 1.0f - (along - dist) / node->length;
            }
        } while (along < dist);
    }
    out->segment = seg;
    out->node = node;
    out->t = t;
    return 1;
}

/* 0x0017d810 (356 B) the point at pos (its t clamped to 0 .. 1); a last
   node only gives its centre for t 0, and 0 */
int Track_PlaceOf(Track *self, TrackPos *pos, Vec4 *out)
{
    Vec4 d;

    VU0_SET_DEFAULT(&d);   /* Vec4() */
    if (pos == NULL)
        return 0;
    if (pos->node == NULL)
        return 0;
    if (pos->node->next == NULL) {
        if (pos->t == 0.0f) {
            out->x = pos->node->center.x;
            out->y = pos->node->center.y;
            out->z = pos->node->center.z;
        }
        return 0;
    }
    if (pos->t < 0.0f)
        pos->t = 0.0f;
    else if (!(pos->t <= 1.0f))
        pos->t = 1.0f;
    __typeof__(pos->node->next) h1 = pos->node->next;
    d.x = h1->center.x - pos->node->center.x;
    d.y = h1->center.y - pos->node->center.y;
    d.z = h1->center.z - pos->node->center.z;
    out->x = pos->node->center.x + pos->t * d.x;
    out->y = pos->node->center.y + pos->t * d.y;
    out->z = pos->node->center.z + pos->t * d.z;
    return 1;
}

/* 0x0017d980 (192 B) the unit direction from node to the next (w 1); 0 for
   a last node or one of no length */
int Track_Direction(Track *self, TrackNode *node, Vec4 *out)
{
    Vec4  d;
    float inv;

    if (out == NULL || node == NULL || node->next == NULL)
        return 0;
    if (node->length <= 0.0f)
        return 0;
    VEC4_SET(&d, node->next->center.x - node->center.x, node->next->center.y - node->center.y, node->next->center.z - node->center.z, 1.0f);
    VU0_Normalize(out, &d);
    return 1;
}

/* 0x0017da40 (772 B) gate placed on the track where the diagonal of its
   box (pos - size to pos + size, on the ground) crosses a cell's centre
   line, over the segments reached from the start (the last crossing
   found wins); gate->trackPos is allocated when missing. 1 when placed */
#pragma optimization_level 4
int Track_PlaceGate(Track *self, GateClass *gate)
{
    TrackWalk *w;
    TrackSegment *hitSeg;
    TrackNode *node;
    TrackNode *next;
    float t;
    float s;
    float hitT;
    s32           found = 0, i, n;
    TrackWalk *stack;
    TrackSegment **links;
    TrackNode *hitNode;

    if (gate == NULL)
        return 0;
    if (self->start == NULL)
        return 0;
    Walk_Alloc(self, &stack);
    if (stack == NULL)
        return 0;
    stack->segment = self->start;
    while (stack != NULL) {
        if (stack->segment->flags & TRACKSEG_VISITED) {
            w = stack;
            stack = stack->next;
            Walk_Free(self, w);
            continue;
        }
        stack->segment->flags |= TRACKSEG_VISITED;
        for (node = stack->segment->nodes; node != NULL && (next = node->next) != NULL; ) {
            if (Segment_Intersect2D(gate->pos.x - gate->size.x, gate->pos.z - gate->size.z,
                                    2.0f * gate->size.x, 2.0f * gate->size.z,
                                    node->center.x, node->center.z,
                                    next->center.x - node->center.x,
                                    next->center.z - node->center.z, &s, &t) &&
                !(s < 0.0f) && s <= 1.0f && !(t < 0.0f) && t <= 1.0f) {
                hitSeg = stack->segment;
                hitNode = node;
                hitT = t;
                found = 1;
                node = NULL;
            } else {
                node = node->next;
            }
        }
        n = stack->segment->linkCount;
        links = stack->segment->links;
        for (i = 0; i < n; i++) {
            if (!(links[i]->flags & TRACKSEG_VISITED)) {
                Walk_Alloc(self, &w);
                if (w == NULL)
                    return 0;
                w->segment = links[i];
                w->next = stack;
                stack = w;
            }
        }
    }
    if (gate->trackPos == NULL) {
        if ((gate->trackPos = (TrackPos *)Mem_Calloc(1, 0xc, kFile, 2909)) == NULL)
            return 0;
    }
    if (found) {
        gate->trackPos->segment = hitSeg;
        gate->trackPos->node = hitNode;
        gate->trackPos->t = hitT;
    }
    ClearVisited(self);
    return found;
}
#pragma optimization_level reset

int Track_DebugDraw(Track *self);

/* 0x0017dd50 (756 B) vtable slot 16: with flags bit 0 the track is drawn
   (DebugDraw) and so are the gates' boxes and the second gate's facing;
   the drawing calls are compiled out, only the corners are worked out */
int Track_Render3D(Track *self)
{
    Vec4 lo, hi;

    VU0_SET_DEFAULT(&lo);   /* Vec4() */
    VU0_SET_DEFAULT(&hi);
    if (self->flags & 1) {
        Track_DebugDraw(self);
        if (self->gates[0] != NULL) {
            *(V4 *)&lo = *(const V4 *)&self->gates[0]->pos - *(const V4 *)&self->gates[0]->size;
            *(V4 *)&hi = *(const V4 *)&self->gates[0]->pos + *(const V4 *)&self->gates[0]->size;
            lo.y += 2.5f;
            hi.y += 2.5f;
        }
        if (self->gates[1] != NULL) {
            *(V4 *)&lo = *(const V4 *)&self->gates[1]->pos - *(const V4 *)&self->gates[1]->size;
            *(V4 *)&hi = *(const V4 *)&self->gates[1]->pos + *(const V4 *)&self->gates[1]->size;
            lo.y += 2.5f;
            hi.y += 2.5f;
            lo = self->gates[1]->pos;
            *(V4 *)&hi = *(const V4 *)&self->gates[1]->pos + *(const V4 *)&self->gates[1]->dir * 10.0f;
            lo.y += 2.5f;
            hi.y += 2.5f;
        }
        if (self->gates[2] != NULL) {
            *(V4 *)&lo = *(const V4 *)&self->gates[2]->pos - *(const V4 *)&self->gates[2]->size;
            *(V4 *)&hi = *(const V4 *)&self->gates[2]->pos + *(const V4 *)&self->gates[2]->size;
            lo.y += 2.5f;
            hi.y += 2.5f;
        }
    }
    (void)lo;
    (void)hi;
    return GameObject_Render3D(&self->base);
}

/* 0x0017e050 (612 B) the track drawn: each cell's edges and centre line,
   5 up, over the segments reached from the start (the line calls are
   compiled out). 0 when the pool runs out */
int Track_DebugDraw(Track *self)
{
    TrackWalk *stack = NULL, *w, *e, *top;
    TrackNode *node;
    Vec4       a, b;
    VU0_SET_DEFAULT(&a);
    VU0_SET_DEFAULT(&b);
    s32        i;

    Walk_Alloc(self, &w);
    if (w == NULL)
        return 0;
    w->segment = self->start;
    w->next = stack;
    stack = w;
    while (stack != NULL) {
        {
            top = stack;
            if (top->segment->flags & TRACKSEG_VISITED) {
                stack = top->next;
                Walk_Free(self, top);
                continue;
            }
            for (node = top->segment->nodes; node != NULL && node->next != NULL; node = node->next) {
                a = node->edge[0];
                b = node->next->edge[0];
                a.y += 5.0f;
                b.y += 5.0f;
                a = node->edge[1];
                b = node->next->edge[1];
                a.y += 5.0f;
                b.y += 5.0f;
                a = node->center;
                b = node->next->center;
                a.y += 5.0f;
                b.y += 5.0f;
            }
            e = stack;
            e->segment->flags |= TRACKSEG_VISITED;
            for (i = 0; i < e->segment->linkCount; i++) {
                if (!(e->segment->links[i]->flags & TRACKSEG_VISITED)) {
                    Walk_Alloc(self, &w);
                    if (w == NULL) {
                        Track_FreeWalkList(self, &stack, 0);
                        return 0;
                    }
                    w->segment = e->segment->links[i];
                    w->next = stack;
                    stack = w;
                }
            }
        }
    }
    (void)a;
    (void)b;
    ClearVisited(self);
    return 1;
}

/* 0x0017e2c0 (352 B) the segments reached from start lose
   TRACKSEG_UNREACHED; 0 without start or when the pool runs out */
int Track_MarkReachable(Track *self, TrackSegment *start)
{
    s32           i, n;
    TrackSegment **links;
    TrackWalk    *stack, *w;

    if (start == NULL)
        return 0;
    Walk_Alloc(self, &stack);
    if (stack == NULL)
        return 0;
    stack->segment = start;
    while (stack != NULL) {
        if (stack->segment->flags & TRACKSEG_VISITED) {
            w = stack;
            stack = stack->next;
            Walk_Free(self, w);
            continue;
        }
        stack->segment->flags |= TRACKSEG_VISITED;
        stack->segment->flags &= ~TRACKSEG_UNREACHED;
        n = stack->segment->linkCount;
        links = stack->segment->links;
        for (i = 0; i < n; i++) {
            if (!(links[i]->flags & TRACKSEG_VISITED)) {
                Walk_Alloc(self, &w);
                if (w == NULL)
                    return 0;
                w->segment = links[i];
                w->next = stack;
                stack = w;
            }
        }
    }
    ClearVisited(self);
    return 1;
}

/* 0x0017e420 (520 B) the nearest place to point over the segments not
   reached from the start (with mustBeInside only those whose cell holds
   the point): into out, its distance into dist, and into inside whether
   the cell of the last segment searched holds the point (that one, not
   the nearest's, as written). 0 when none */
int Track_NearestUnreached(Track *self, const Vec4 *point, TrackPos *out, s32 *inside,
                           float *dist, s32 mustBeInside)
{
    TrackPos       pos, best;
    TrackSegment **seg;
    float          d, bestDist = -1.0f;
    s32            i;

    if (point == NULL)
        return 0;
    if (out == NULL && inside == NULL && dist == NULL)
        return 0;
    memset(&best, 0, 12);
    seg = self->segments;
    for (i = 0; i < self->segmentCount; i++, seg++) {
        if ((*seg)->flags & TRACKSEG_UNREACHED) {
            Track_NearestOnSegment(self, NULL, point, *seg, &pos, &d, 1);
            if (!mustBeInside ||
                (pos.node != NULL && pos.node->next != NULL &&
                 Track_InsideCell(self, *(const TrackPoint *)point, pos.node, pos.node->next))) {
                if (d < bestDist || bestDist < 0.0f) {
                    bestDist = d;
                    best = pos;
                }
            }
        }
    }
    if (best.segment == NULL)
        return 0;
    if (out != NULL) {
        out->segment = best.segment;
        out->node = best.node;
        out->t = best.t;
    }
    if (dist != NULL)
        *dist = bestDist;
    if (inside != NULL) {
        if (pos.node != NULL && pos.node->next != NULL &&
            Track_InsideCell(self, *(const TrackPoint *)point, pos.node, pos.node->next))
            *inside = 1;
        else
            *inside = 0;
    }
    return 1;
}

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x004208c0 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x004208d8 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x004208e8 */
static const void *TrackType_typeinfo_bases[] = {            /* 0x004208f0 */
    (void *)BaseObject_typeinfo, 0, (void *)GameObject_typeinfo, 0, 0, 0,
};
static const void *TrackType_typeinfo[2] = { "TrackType", TrackType_typeinfo_bases };           /* 0x00420908 */
s64 BaseObject_RefCount(struct BaseObject *);
void GameObject_DumpHierarchy(struct GameObject *, char const *, unsigned int, int);
int GameObject_HandleEvent(struct GameObject *, int);
int GameObject_HandlePacket(struct GameObject *, int, int, int, int, int);
int GameObject_KeyUp(struct GameObject *, int, int);
void GameObject_Kill(struct GameObject *);
int GameObject_LostFocus(struct GameObject *);
void GameObject_OnActivate(struct GameObject *);
void GameObject_OnDeactivate(struct GameObject *);
int GameObject_RenderPost3D(struct GameObject *);
int GameObject_Restore(struct GameObject *);
int GameObject_Slot13(struct GameObject *);
int GameObject_TickInactive(struct GameObject *, float);
void *TrackType_vtable[] = {                  /* 0x00453420 */
    (void *)TrackType_typeinfo, 0, (void *)Track_dtor, (void *)BaseObject_AddRef, (void *)GameObject_Release,
    (void *)BaseObject_RefCount, (void *)GameObject_Deactivate, (void *)GameObject_DeactivateTree,
    (void *)GameObject_Activate, (void *)GameObject_ActivateTree, (void *)GameObject_OnDeactivate,
    (void *)GameObject_OnActivate, (void *)GameObject_Self, (void *)GameObject_TickInactive,
    (void *)Track_Tick, (void *)GameObject_Slot13, (void *)GameObject_PrepareGeom,
    (void *)GameObject_RenderPre3D, (void *)Track_Render3D, (void *)GameObject_RenderPost3D,
    (void *)GameObject_Pause, (void *)GameObject_LostFocus, (void *)GameObject_Restore,
    (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp, (void *)GameObject_KeyDown,
    (void *)GameObject_HandlePacket, (void *)GameObject_Kill, (void *)GameObject_DumpHierarchy,
};

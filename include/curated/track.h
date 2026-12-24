/* track.h - TrackType (TU Track.cpp), the race track: a graph of segments,
 * each a chain of nodes along its centre line with the track's two edges,
 * the lines laid along it, and the gates the track file places. For the
 * curated TUs.
 */
#ifndef CURATED_TRACK_H
#define CURATED_TRACK_H

#include "curated/psx_render.h"               /* GameObject, Vec4 */

typedef struct TrackNode TrackNode;
typedef struct TrackSegment TrackSegment;
typedef struct TrackLine TrackLine;
typedef struct TrackLinePoint TrackLinePoint;

/* a node of a segment (0x60 B, chunk 8) */
struct TrackNode {
    s32         id;                 /* +0x00 Track.nodeCount when it was read */
    s32         field_4;            /* +0x04 chunk 0x17: TNODE_* (vehicle_ai.h) */
    u8          pad08[8];
    Vec4        center;             /* +0x10 chunk 9 (x, z placed and scaled, y scaled) */
    Vec4        edge[2];            /* +0x20 the track's edges here (chunks 10, 11) */
    float       length;             /* +0x40 on the ground (x, z) to the next node */
    float       field_44;           /* +0x44 -1; chunk 0x12: the AI's speed here (-1: 150) */
    float       field_48;           /* +0x48 chunk 0x1a: the jump's height (VehicleAI) */
    float       field_4c;           /* +0x4c chunk 0x1b: a ramp's preload (VehicleAI) */
    TrackNode  *prev;               /* +0x50 */
    TrackNode  *next;               /* +0x54 */
    u8          pad58[8];
};

/* a segment of the track (0x30 B, chunk 5) */
struct TrackSegment {
    u32         flags;              /* +0x00 TRACKSEG_*; the file's (chunk 6) | 0xc1 */
    u8          pad04[4];
    float       length;             /* +0x08 the nodes' lengths summed */
    float       field_c;            /* +0x0c chunk 0x18; LookAhead picks the link nearest a
                                       target value of it (TRACKSEG_BY_VALUE) */
    TrackNode  *nodes;              /* +0x10 */
    TrackNode  *lastNode;           /* +0x14 */
    s32         linkCount;          /* +0x18 chunk 13 */
    float       pathDist;           /* +0x1c a path search's distance from here */
    s32         lineCount;          /* +0x20 chunk 0x1c */
    TrackLine  *lines;              /* +0x24 */
    TrackSegment *pathNext;         /* +0x28 a path search's way on from here */
    TrackSegment **links;           /* +0x2c the segments it leads to (chunk 14 gives indices,
                                       made pointers after the file is read) */
};

#define TRACKSEG_FILE           0x001   /* read from the file (others are freed with the walk
                                           lists that hold them) */
#define TRACKSEG_VISITED        0x004   /* a graph walk's mark, cleared after it */
#define TRACKSEG_BY_VALUE       0x008   /* LookAhead: the link whose field_c is nearest */
#define TRACKSEG_RANDOM         0x020   /* LookAhead: a link picked at random */
#define TRACKSEG_40             0x040   /* set on the file's segments; LookAhead's mode 2
                                           avoids such links, the others take them by length */
#define TRACKSEG_UNREACHED      0x080   /* not reached from the start segment */
#define TRACKSEG_100            0x100

/* a line laid along a segment (0x24 B, chunk 0x1d) */
struct TrackLine {
    s32         id;                 /* +0x00 Track.lineCount when it was read */
    s32         field_4;            /* +0x04 chunk '!' */
    s32         field_8;            /* +0x08 chunk ' ' */
    s32         field_c;            /* +0x0c chunk 0x1e */
    s32         field_10;           /* +0x10 chunk 0x1f */
    TrackLinePoint *points;         /* +0x14 */
    TrackLinePoint *lastPoint;      /* +0x18 */
    u8          pad1c[4];
    TrackLine  *next;               /* +0x20 */
};

/* a point of a line (0x40 B, chunk '"') */
struct TrackLinePoint {
    u8          pad0[4];
    s32         field_4;            /* +0x04 chunk '#' */
    u8          pad08[8];
    Vec4        pos;                /* +0x10 chunk '$' (placed and scaled like the nodes) */
    float       length;             /* +0x20 on the ground to the next point */
    s32         field_24;           /* +0x24 chunk '%' */
    s32         field_28;           /* +0x28 chunk '&' */
    TrackLinePoint *prev;           /* +0x2c */
    TrackLinePoint *next;           /* +0x30 */
    u8          pad34[0xc];
};

/* a place on the track: how far (0 .. 1) from node towards node->next */
typedef struct TrackPos {
    TrackSegment *segment;          /* +0x0 */
    TrackNode  *node;               /* +0x4 */
    float       t;                  /* +0x8 */
} TrackPos;

/* the three pools Track_Read sizes at ten entries per segment, as free
   lists: a graph walk's stack, a list of segments, a list of places */
typedef struct TrackWalk {
    u32         flags;              /* +0x0 bit 1: the segment is gone through backwards
                                       (Track_Advance) */
    TrackSegment *segment;          /* +0x4 */
    struct TrackWalk *prev;         /* +0x8 */
    struct TrackWalk *next;         /* +0xc */
} TrackWalk;

typedef struct TrackSegList {
    s32         field_0;
    TrackSegment *segment;          /* +0x4 */
    struct TrackSegList *next;      /* +0x8 */
} TrackSegList;

typedef struct TrackHit {
    TrackPos    pos;                /* +0x0 */
    struct TrackHit *next;          /* +0xc */
} TrackHit;

/* GateClass (vtable 0x454330 : GameObject, 0x90 B; TU Gates.cpp): a gate
   the track file places (chunks 0xf, 0x10, 0x19), a line across x/z */
typedef struct GateClass {
    GameObject  base;               /* +0x00 */
    s32         field_30;           /* +0x30 GATE_* (the track's: 3) */
    u8          pad34[0xc];
    Vec4        pos;                /* +0x40 placed and scaled; the line's middle (or start) */
    Vec4        dir;                /* +0x50 facing: the way it is crossed */
    Vec4        size;               /* +0x60 x, z: the line's half (or whole) length */
    float       field_70;           /* +0x70 scaled */
    float       field_74;           /* +0x74 the height above pos it counts to (150;
                                       < 0: any) */
    float       field_78;           /* +0x78 */
    float       range;              /* +0x7c compared with the squared distance (<= 0: any) */
    u8          pad80[4];
    TrackPos   *trackPos;           /* +0x84 where it is on the track */
    s32         field_88;           /* +0x88 */
    u8          pad8c[4];
} GateClass;

#define GATE_ACTIVE             0x01
#define GATE_ANY_WAY            0x04    /* crossed either way */
#define GATE_FROM_POS           0x08    /* the line runs from pos along size (not about pos) */

GateClass *GateClass_ctor(GateClass *self, int active);                         /* 0x001a9400 */
s32   GateClass_Crossed(GateClass *self, const Vec4 *pos, const Vec4 *prev);   /* 0x001a95b0 */

/* TrackType (vtable 0x453420 : GameObject, 0xb0 B) */
typedef struct Track {
    GameObject  base;               /* +0x00 */
    u32         flags;              /* +0x30 chunk ')'; bit 0: Render3D draws the track;
                                       bit 1: Locate keeps a hit by its way along */
    float       field_34;           /* +0x34 200 */
    float       field_38;           /* +0x38 200 */
    s32         segmentCount;       /* +0x3c chunk 1 */
    s32         nodeCount;          /* +0x40 */
    s32         lineCount;          /* +0x44 */
    TrackSegment *start;            /* +0x48 segments[0] */
    TrackSegment **segments;        /* +0x4c */
    float       lapLength;          /* +0x50 the shortest way round, from the second gate
                                       (or the start) back to it */
    GateClass  *gates[3];           /* +0x54 chunks 0xf, 0x10, 0x19 */
    float       field_60;           /* +0x60 100; chunk 0x13 */
    float       field_64;           /* +0x64 0.9; chunk 0x14 */
    float       field_68;           /* +0x68 1.5; chunk 0x15 */
    float       field_6c;           /* +0x6c 0.5; chunk 0x16 */
    float       field_70;           /* +0x70 4; chunk '(' */
    u8          pad74[0xc];
    Vec4        origin;             /* +0x80 x (chunk 2) and z (chunk 3) the file's are placed at */
    float       scale;              /* +0x90 chunk 4 */
    TrackWalk  *walks;              /* +0x94 */
    TrackWalk  *freeWalks;          /* +0x98 */
    TrackSegList *segLists;         /* +0x9c */
    TrackSegList *freeSegLists;     /* +0xa0 */
    TrackHit   *hits;               /* +0xa4 */
    TrackHit   *freeHits;           /* +0xa8 */
    s32         mode;               /* +0xac LookAhead's choice of link: 3 (the default) the
                                       shortest, 2 the shortest without TRACKSEG_40, 1 the
                                       longest; Track_Load's third argument */
} Track;

Track *Track_ctor(Track *self, int active);                                     /* 0x00179330 */
Track *Track_Load(Track *self, const char *path, s32 mode);                     /* 0x001793e0 */
int   Track_FindNearest(Track *self, const Vec4 *point, TrackPos *pos, float *dist,
                        s32 unused);                                            /* 0x0017b290 */

GateClass *GateClass_Set(GateClass *self, s32 flags, const Vec4 *pos, const Vec4 *dir,
                         const Vec4 *size, const float *f70, const float *height); /* 0x001a9530 */
int   Track_Locate(Track *self, float ahead, float behind, const Vec4 *point, const TrackPos *ref,
                   TrackWalk *ring, TrackPos *out, float *along);              /* 0x0017be80 */
int   Track_FreeWalkList(Track *self, TrackWalk **list, s32 force);            /* 0x0017c890 */
int   Track_ShortestPath(Track *self, const TrackPos *from, const TrackPos *to, TrackWalk **path,
                         float *dist, s32 skipExcluded);                       /* 0x0017ca00 */
float Track_Distance(Track *self, const TrackPos *from, const TrackPos *to,
                     s32 skipExcluded);                                         /* 0x0017d3c0 */
int   Track_Advance(Track *self, float dist, const TrackPos *from, TrackPos *out, TrackWalk **path,
                    s8 dir);                                                    /* 0x0017d550 */
int   Track_PlaceOf(Track *self, TrackPos *pos, Vec4 *out);                     /* 0x0017d810 */
int   Track_Direction(Track *self, TrackNode *node, Vec4 *out);                 /* 0x0017d980 */
int   Track_PlaceGate(Track *self, GateClass *gate);                            /* 0x0017da40 */

/* a point passed by value as one quadword (the callee copies it with lq / sq):
   Track_InsideCell's */
typedef unsigned int TrackQ128 __attribute__((mode(TI)));
typedef union TrackPoint { TrackQ128 q; Vec4 v; } TrackPoint;

#endif /* CURATED_TRACK_H */

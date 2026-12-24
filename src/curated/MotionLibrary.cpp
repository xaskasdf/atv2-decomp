/* MotionLibrary.cpp - curated reconstruction of TU "MotionLibrary.cpp"
 * (0x1c9dc0-0x1cb7df, asserts at 0x425b30): Motion, a set of key-frame
 * position and rotation tracks (curated/keyframe.h), and MotionLibrary,
 * the motions shared by name (see curated/motion.h). KeyFrameController.cpp
 * ends before it; the quaternion packing tables follow at 0x1cb7e0.
 *
 * A motion's settings come from a parameter block section ("Name",
 * "VUE", "FrameCount", "Looping", "FPS", "Interpolate*", "*Type",
 * "TransitionTime"), its tracks from the .MOT file named by "VUE": the
 * frame count (negated and followed by it from version 2), the bone names
 * (version 3), the duration, the track types and counts, then each
 * track's keys as stored (version 1 rotations as floats).
 *
 * Checked against the disassembly.
 */
#include "curated/vcall.h"
#include "curated/motion.h"
#include "curated/character.h"      /* Character (the motion controller) */
#include "curated/data_access.h"        /* File_* */
#include "curated/vu0.h"
#include "curated/v4.h"

/* the vector header's per-TU block (unused here; dynamically initialised: the original's __sinit) */
static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004991b0 (not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004991c0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004991d0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004991e0 (not used) */

typedef struct ParameterBlock { u8 opaque[0x440]; } ParameterBlock;
extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* FUN_001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* 0x00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* 0x00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* FUN_00141810 */
extern int   ParameterBlock_GetText(ParameterBlock *pb, const char *key, char *out,
                                    s32 max);                                  /* FUN_00141ca0 */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                     /* FUN_00142150 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* FUN_001421b0 */
extern int   ParameterBlock_GetFloat(ParameterBlock *pb, const char *key, float def,
                                     float *out);                              /* FUN_00142200 */
extern void *__construct_new_array(void *block, void *ctor, void *dtor, u32 size,
                                   u32 count);                                  /* 0x0034d200 */
extern void  __destroy_new_array(void *array, void *dtor);                      /* 0x0034cfc0 */


#define KFC_CALL(c, slot, T)    VIRTUAL_CALL((c), vptr, (slot), T)

static const char kFile[] = "MotionLibrary.cpp";

/* the vector header's origin and axes (0x004991b0-0x004991e0) are set by
   this TU's static initializer (0x0044e580) and not used */

/* the game's motion library, made by the static initializer (inlined
   there) */
static inline MotionLibrary *MotionLibrary_New(void)
{
    void *mem = Mem_New(sizeof(MotionLibrary), kFile, 21);

    return mem != NULL ? MotionLibrary_ctor((MotionLibrary *)mem) : (MotionLibrary *)mem;
}

MotionLibrary *g_motionLibrary = MotionLibrary_New();      /* 0x004991f0 */

/* the last '.' of path, NULL with none (inlined) */
static inline char *Path_FindExtension(char *path)
{
    return strrchr(path, '.');
}

/* ===================================================================== Motion */

/* 0x001c9dc0 (108 B) */
Motion *Motion_ctor(Motion *self)
{
    self->name = NULL;
    self->transitionTime = 0.0f;
    self->fps = 0;
    self->looping = 0;
    self->linearPos = NULL;
    self->bezierPos = NULL;
    self->byteRots = NULL;
    self->shortRots = NULL;
    self->positions = NULL;
    self->rotations = NULL;
    self->posCount = 0;
    self->rotCount = 0;
    self->rotType = MOTION_ROT_BYTE_AXIS;
    self->posType = MOTION_POS_BEZIER;
    self->refCount = 0;
    self->duration = 0.0f;
    self->frameCount = 0;
    self->names = NULL;
    self->nameCount = 0;
    return self;
}

/* 0x001c9e30 (340 B) */
Motion *Motion_dtor(Motion *self, short flag)
{
    s32 i;

    if (self != NULL) {
        if (self->linearPos != NULL)
            __destroy_new_array(self->linearPos, (void *)LinearPositionController_dtor);
        if (self->bezierPos != NULL)
            __destroy_new_array(self->bezierPos, (void *)BezierPositionController_dtor);
        if (self->byteRots != NULL)
            __destroy_new_array(self->byteRots, (void *)ByteAxisRotationController_dtor);
        if (self->shortRots != NULL)
            __destroy_new_array(self->shortRots, (void *)ShortAxisRotationController_dtor);
        if (self->rotations != NULL)
            Mem_FreeUntagged(self->rotations);
        if (self->positions != NULL)
            Mem_FreeUntagged(self->positions);
        if (self->name != NULL)
            Mem_FreeUntagged(self->name);
        if (self->nameCount != 0 && self->names != NULL) {
            for (i = 0; i < self->nameCount; i++)
                Mem_Free(self->names[i], kFile, 86);
            Mem_Free(self->names, kFile, 88);
        }
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x001c9f90 (32 B) t past the motion's end */
int Motion_IsPast(Motion *self, float t)
{
    if (t > self->duration)
        return 1;
    return 0;
}

/* 0x001c9fb0 (860 B) n rotation tracks of the motion's type */
void Motion_AllocRotations(Motion *self, s32 n)
{
    s32 i;

    if (n == 0) {
        self->rotations = NULL;
        return;
    }
    self->rotations = (KeyFrameController **)Mem_Alloc(n * 4, kFile, 114);
    if (self->rotType == MOTION_ROT_BYTE_AXIS) {
        self->byteRots = (KeyFrameController *)__construct_new_array(
            Mem_Alloc(n * sizeof(KeyFrameController) + 0x10, kFile, 117),
            (void *)ByteAxisRotationController_ctor, (void *)ByteAxisRotationController_dtor,
            sizeof(KeyFrameController), n);
        for (i = 0; i < n; i++)
            self->rotations[i] = &self->byteRots[i];
    } else if (self->rotType == MOTION_ROT_SHORT_AXIS) {
        self->shortRots = (KeyFrameController *)__construct_new_array(
            Mem_Alloc(n * sizeof(KeyFrameController) + 0x10, kFile, 123),
            (void *)ShortAxisRotationController_ctor, (void *)ShortAxisRotationController_dtor,
            sizeof(KeyFrameController), n);
        for (i = 0; i < n; i++)
            self->rotations[i] = &self->shortRots[i];
    }
}

/* 0x001ca310 (860 B) n position tracks of the motion's type */
void Motion_AllocPositions(Motion *self, s32 n)
{
    s32 i;

    if (n == 0) {
        self->positions = NULL;
        return;
    }
    self->positions = (KeyFrameController **)Mem_Alloc(n * 4, kFile, 143);
    if (self->posType == MOTION_POS_LINEAR) {
        self->linearPos = (KeyFrameController *)__construct_new_array(
            Mem_Alloc(n * sizeof(KeyFrameController) + 0x10, kFile, 146),
            (void *)LinearPositionController_ctor, (void *)LinearPositionController_dtor,
            sizeof(KeyFrameController), n);
        for (i = 0; i < n; i++)
            self->positions[i] = &self->linearPos[i];
    } else if (self->posType == MOTION_POS_BEZIER) {
        self->bezierPos = (KeyFrameController *)__construct_new_array(
            Mem_Alloc(n * sizeof(KeyFrameController) + 0x10, kFile, 152),
            (void *)BezierPositionController_ctor, (void *)BezierPositionController_dtor,
            sizeof(KeyFrameController), n);
        for (i = 0; i < n; i++)
            self->positions[i] = &self->bezierPos[i];
    }
}

/* ============================================================== MotionLibrary */

/* 0x001ca670 (40 B) */
MotionLibrary *MotionLibrary_ctor(MotionLibrary *self)
{
    self->count = 0;
    self->motions = NULL;
    self->memUsed = 0;
    self->field_8 = 0;
    self->field_c = 0;
    self->keepLoaded = 0;
    self->field_14 = 1;
    return self;
}

/* 0x001ca6a0 (276 B) a reference to m dropped: the last one deletes it
   and takes it out of the list (unless keepLoaded). 1 when deleted. */
int MotionLibrary_Release(MotionLibrary *self, Motion *m)
{
    int deleted = 0;
    s32 i;

    for (i = self->count - 1; i >= 0; i--) {
        if (self->motions[i] == m)
            break;
    }
    if (!(i < 0)) {
        if (m->refCount > 0) {
            m->refCount--;
            if (!(m->refCount > 0) && self->keepLoaded == 0) {
                Motion_dtor(m, 1);
                self->motions[i] = NULL;
                deleted = 1;
                for (; i < self->count - 1; i++)
                    self->motions[i] = self->motions[i + 1];
                self->count -= 1;
                self->motions = (Motion **)Mem_Realloc(self->motions, self->count * 4, kFile, 238);
            }
        }
    }
    return deleted;
}

int   MotionLibrary_LoadFile(MotionLibrary *self, const char *path, Motion *m);

/* 0x001ca7c0 (996 B) the motion of a MotionController's parameter block
   section: the one of that name already loaded, else a new one (its
   unset settings the controller's defaults) loaded and added. Its file
   is the "VUE" name in the controller's directory, with a .MOT
   extension. */
Motion *MotionLibrary_LoadControllerMotion(MotionLibrary *self, Character *mc, const char *section)
{
    char name[260];
    char vue[260];
    char path[260];
    char text[64];
    s32 value;
    Motion *m;

    ParameterBlock_SelectSection(mc->config, section);
    ParameterBlock_GetString(mc->config, "Name", "NONE", name, -1);
    m = MotionLibrary_Find(self, name, 0);
    if (m != NULL)
        return m;
    m = (Motion *)Mem_New(sizeof(Motion), kFile, 296);
    if (m != NULL)
        m = Motion_ctor(m);
    m->refCount = 0;
    self->memUsed += sizeof(Motion);
    m->name = (char *)Mem_Alloc(strlen(name) + 1, kFile, 305);
    strcpy(m->name, name);
    ParameterBlock_GetString(mc->config, "VUE", "NONE", vue, -1);
    strcpy(path, "");
    strcat(path, mc->directory);
    strcat(path, vue);
    ParameterBlock_GetInt(mc->config, "FrameCount", 0, &m->frameCount);
    ParameterBlock_GetInt(mc->config, "Looping", 0, &value);
    m->looping = value;
    ParameterBlock_GetInt(mc->config, "FPS", 15, &m->fps);
    ParameterBlock_GetInt(mc->config, "InterpolatePosition", mc->interpolatePosition, &value);
    m->interpolatePosition = value;
    ParameterBlock_GetInt(mc->config, "InterpolateRotation", mc->interpolateRotation, &value);
    m->interpolateRotation = value;
    if (ParameterBlock_GetText(mc->config, "RotationType", text, -1)) {
        if (stricmp(text, "BYTEAXIS") == 0)
            m->rotType = MOTION_ROT_BYTE_AXIS;
        else if (stricmp(text, "SHORTAXIS") == 0)
            m->rotType = MOTION_ROT_SHORT_AXIS;
        else
            m->rotType = mc->rotType;
    } else {
        m->rotType = mc->rotType;
    }
    if (ParameterBlock_GetText(mc->config, "PositionType", text, -1)) {
        if (stricmp(text, "LINEAR") == 0)
            m->posType = MOTION_POS_LINEAR;
        else if (stricmp(text, "BEZIER") == 0)
            m->posType = MOTION_POS_BEZIER;
        else
            m->posType = mc->posType;
    } else {
        m->posType = mc->posType;
    }
    {
        char *ext = Path_FindExtension(path);

        if (ext != NULL)
            strcpy(ext, ".MOT");
        else
            strcat(path, ".MOT");
    }
    MotionLibrary_LoadFile(self, path, m);
    if (!ParameterBlock_GetFloat(mc->config, "TransitionTime", 0.0f, &m->transitionTime)) {
        m->transitionTime = 0.25f * m->duration;
        if (!(m->transitionTime <= 0.5f))
            m->transitionTime = 0.5f;
    }
    MotionLibrary_Add(self, m);
    return self->motions[self->count - 1];
}

/* 0x001cabb0 (1040 B) the motion of a library file's section, as
   LoadControllerMotion with fixed defaults (interpolated, byte axis
   rotations, Bezier positions, the transition a quarter of the frames'
   time, at most 0.5). NULL when its file does not load (the motion
   leaked, as the original). */
Motion *MotionLibrary_LoadMotion(MotionLibrary *self, ParameterBlock *pb, const char *section,
                                 const char *dir)
{
    char name[260];
    char vue[260];
    char path[260];
    char text[64];
    s32 value;
    Motion *m;

    ParameterBlock_SelectSection(pb, section);
    ParameterBlock_GetString(pb, "Name", "NONE", name, -1);
    m = MotionLibrary_Find(self, name, 0);
    if (m != NULL)
        return m;
    m = (Motion *)Mem_New(sizeof(Motion), kFile, 391);
    if (m != NULL)
        m = Motion_ctor(m);
    m->refCount = 0;
    self->memUsed += sizeof(Motion);
    m->name = (char *)Mem_Alloc(strlen(name) + 1, kFile, 400);
    strcpy(m->name, name);
    ParameterBlock_GetString(pb, "VUE", "NONE", vue, -1);
    strcpy(path, "");
    strcat(path, dir);
    strcat(path, vue);
    ParameterBlock_GetInt(pb, "FrameCount", 0, &m->frameCount);
    ParameterBlock_GetInt(pb, "Looping", 0, &value);
    m->looping = value;
    ParameterBlock_GetInt(pb, "FPS", 15, &m->fps);
    ParameterBlock_GetInt(pb, "InterpolatePosition", 1, &value);
    m->interpolatePosition = value;
    ParameterBlock_GetInt(pb, "InterpolateRotation", 1, &value);
    m->interpolateRotation = value;
    if (ParameterBlock_GetText(pb, "RotationType", text, -1)) {
        if (stricmp(text, "BYTEAXIS") == 0)
            m->rotType = MOTION_ROT_BYTE_AXIS;
        else if (stricmp(text, "SHORTAXIS") == 0)
            m->rotType = MOTION_ROT_SHORT_AXIS;
        else
            m->rotType = MOTION_ROT_BYTE_AXIS;
    } else {
        m->rotType = MOTION_ROT_BYTE_AXIS;
    }
    if (ParameterBlock_GetText(pb, "PositionType", text, -1)) {
        if (stricmp(text, "LINEAR") == 0)
            m->posType = MOTION_POS_LINEAR;
        else if (stricmp(text, "BEZIER") == 0)
            m->posType = MOTION_POS_BEZIER;
        else
            m->posType = MOTION_POS_BEZIER;
    } else {
        m->posType = MOTION_POS_BEZIER;
    }
    if (!ParameterBlock_GetFloat(pb, "TransitionTime", 0.0f, &m->transitionTime)) {
        m->transitionTime = (float)m->frameCount / (float)m->fps / 4.0f;
        if (!(m->transitionTime <= 0.5f))
            m->transitionTime = 0.5f;
    }
    {
        char *ext = Path_FindExtension(path);

        if (ext != NULL)
            strcpy(ext, ".MOT");
        else
            strcat(path, ".MOT");
    }
    if (!MotionLibrary_LoadFile(self, path, m))
        return NULL;
    MotionLibrary_Add(self, m);
    return self->motions[self->count - 1];
}

/* 0x001cafc0 (112 B) m appended */
void MotionLibrary_Add(MotionLibrary *self, Motion *m)
{
    self->motions = (Motion **)Mem_Realloc(self->motions, (self->count + 1) * 4, kFile, 475);
    self->motions[self->count] = m;
    self->count++;
}

/* 0x001cb030 (148 B) the motion of that name (case ignored), NULL with
   none */
Motion *MotionLibrary_Find(MotionLibrary *self, const char *name, int unused)
{
    s32 i;

    for (i = 0; i < self->count; i++) {
        if (stricmp(self->motions[i]->name, name) == 0)
            return self->motions[i];
    }
    return NULL;
}

/* 0x001cb0d0 (1476 B) m's tracks read from its .MOT file; 0 when it does
   not open */
int MotionLibrary_LoadFile(MotionLibrary *self, const char *path, Motion *m)
{
    s64 file;
    s32 version, len, i;
    Vec4 q;
    float time;

    file = (s64)File_Open(g_fileReader, path, "rb");
    if (file == -1)
        return 0;
    version = 1;
    File_ReadBytes(g_fileReader, file, &m->frameCount, 4);
    if (m->frameCount < 0) {
        version = -m->frameCount;
        File_ReadBytes(g_fileReader, file, &m->frameCount, 4);
    }
    if (version >= 3) {
        File_ReadBytes(g_fileReader, file, &m->nameCount, 4);
        m->names = (char **)Mem_AllocTemp(m->nameCount * 4, kFile, 534);
        for (s32 i = 0; i < m->nameCount; i++) {
            File_ReadBytes(g_fileReader, file, &len, 4);
            m->names[i] = (char *)Mem_AllocTemp(len, kFile, 539);
            File_ReadBytes(g_fileReader, file, m->names[i], len);
        }
    } else {
        m->nameCount = 0;
        m->names = NULL;
    }
    File_ReadBytes(g_fileReader, file, &m->duration, 4);
    File_ReadBytes(g_fileReader, file, &m->rotType, 4);
    File_ReadBytes(g_fileReader, file, &m->posType, 4);
    File_ReadBytes(g_fileReader, file, &m->posCount, 4);
    File_ReadBytes(g_fileReader, file, &m->rotCount, 4);
    Motion_AllocRotations(m, m->rotCount);
    Motion_AllocPositions(m, m->posCount);

    for (i = 0; i < m->posCount; i++) {
        File_ReadBytes(g_fileReader, file, &m->positions[i]->keyCount, 4);
        Stream_Read(g_fileReader, file, m->positions[i], 4, 1);
        KFC_CALL(m->positions[i], POS_SLOT_RESERVE, void (*)(KeyFrameController *, s32))(m->positions[i], m->positions[i]->keyCount);
        if (m->posType == MOTION_POS_LINEAR)
            Stream_Read(g_fileReader, file, m->positions[i]->keys,
                        m->positions[i]->keyCount * sizeof(LinearPosKey), 1);
        else if (m->posType == MOTION_POS_BEZIER)
            Stream_Read(g_fileReader, file, m->positions[i]->keys,
                        m->positions[i]->keyCount * sizeof(BezierPosKey), 1);
    }

    for (i = 0; i < m->rotCount; i++) {
        Stream_Read(g_fileReader, file, &m->rotations[i]->keyCount, 4, 1);
        Stream_Read(g_fileReader, file, m->rotations[i], 4, 1);
        KFC_CALL(m->rotations[i], ROT_SLOT_RESERVE, void (*)(KeyFrameController *, s32))(m->rotations[i], m->rotations[i]->keyCount);
        if (version >= 2) {
            if (m->rotType == MOTION_ROT_BYTE_AXIS) {
                Stream_Read(g_fileReader, file, m->rotations[i]->keys,
                            m->rotations[i]->keyCount * sizeof(ByteRotKey), 1);
                for (s32 j = 0; j < m->rotations[i]->keyCount; j++) {
                    /* (an empty loop, as the original) */
                }
            } else if (m->rotType == MOTION_ROT_SHORT_AXIS) {
                Stream_Read(g_fileReader, file, m->rotations[i]->keys,
                            m->rotations[i]->keyCount * sizeof(ShortRotKey), 1);
                for (s32 j = 0; j < m->rotations[i]->keyCount; j++) {
                    /* (an empty loop, as the original) */
                }
            }
        } else {
            for (s32 j = 0; j < m->rotations[i]->keyCount; j++) {
                File_ReadBytes(g_fileReader, file, &time, 4);
                File_ReadBytes(g_fileReader, file, &q.y, 4);
                File_ReadBytes(g_fileReader, file, &q.z, 4);
                File_ReadBytes(g_fileReader, file, &q.w, 4);
                File_ReadBytes(g_fileReader, file, &q.x, 4);
                KFC_CALL(m->rotations[i], ROT_SLOT_SET_KEY,
                         void (*)(KeyFrameController *, s32, const float *, const Vec4 *))(m->rotations[i], j,
                                                                                         &time,
                                                                                         &q);
            }
        }
    }
    File_Close(g_fileReader, file);
    return 1;
}

/* 0x001cb6a0 (308 B) the motions of a library file: its "General info"
   gives "NumberOfMotions" and their "ContentDirectory", then sections
   "MOTION 1".. Each loaded motion is added a second time (LoadMotion
   added it, as the original). 0 when it does not open or has none. */
int MotionLibrary_Load(MotionLibrary *self, const char *path)
{
    char section[80];
    char dir[260];
    s32 count;
    s32 i;
    Motion *m;
    ParameterBlock pb;

    ParameterBlock_ctor(&pb);
    if (!ParameterBlock_Open(&pb, path, 0)) {
        ParameterBlock_dtor(&pb, -1);
        return 0;
    }
    if (ParameterBlock_SelectSection(&pb, "General info")) {
        ParameterBlock_GetInt(&pb, "NumberOfMotions", 0, &count);
        ParameterBlock_GetString(&pb, "ContentDirectory", "", dir, -1);
        if (count == 0) {
            ParameterBlock_dtor(&pb, -1);
            return 0;
        }
        for (i = 1; i <= count; i++) {
            snprintf(section, sizeof(section), "MOTION %i", i);
            m = MotionLibrary_LoadMotion(self, &pb, section, dir);
            if (m != NULL)
                MotionLibrary_Add(self, m);
        }
    }
    ParameterBlock_dtor(&pb, -1);
    return 1;
}

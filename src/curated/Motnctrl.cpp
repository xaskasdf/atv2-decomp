/* Motnctrl.cpp - curated reconstruction of TU "Motnctrl.cpp"
 * (0x13c390-0x140d8f, asserts at 0x41eb10): Character (typeinfo 0x41ecc8;
 * see curated/character.h), the riders' skinned models and the motions
 * that drive them. The TU before it (to 0x13c38f) holds the integrator
 * and the lookup curves; another TU follows at 0x140d90.
 *
 * Part 1 (0x13c390-0x13d79f): the bone map, the bone and mirror files,
 * the motions' list, construction, Load (with the .mcf's "General info"),
 * the model and the dtor.
 * Part 2 (0x13d7a0-0x13ed0f): Update and the blends, the saved poses and
 * picking motions.
 * Part 3 (0x13ed10-0x140d8f): posing motions at a phase (one, two or four
 * mixed), copying a character, bone masks, the attachments, the bone
 * maps' ContainerList copy and the GameObject dtor thunk.
 *
 * Checked against the disassembly (and the readable dump's control flow).
 */
#define CURATED_VEC4_ALIGNED   /* the original Vec4 (16-byte aligned; by-value copies lq/sq) */
#include "curated/vu0.h"
#include "curated/character.h"
#include "curated/vtables.h"
#include "curated/vcall.h"
#include "curated/ik_chain.h"          /* IKChain_Solve */
#include "curated/psx_render.h"         /* Mem_*, strcpy, strcat, strlen, memcpy */
#include "curated/data_access.h"        /* DataAccess */
#include "curated/psx_file_io.h"       /* SplitPath */
#include "curated/vec4_make.h"
#include "curated/v4.h"

typedef struct ParameterBlock {
    u8          opaque[0x440];
} ParameterBlock;

extern ParameterBlock *ParameterBlock_ctor(ParameterBlock *pb);                 /* 0x001412c0 */
extern void  ParameterBlock_dtor(ParameterBlock *pb, short flag);               /* 0x00141310 */
extern int   ParameterBlock_Open(ParameterBlock *pb, const char *path, int mode); /* 0x00141630 */
extern int   ParameterBlock_SelectSection(ParameterBlock *pb, const char *name); /* 0x00141810 */
extern int   ParameterBlock_GetText(ParameterBlock *pb, const char *key, char *out,
                                    s32 max);                                   /* 0x00141ca0 */
extern int   ParameterBlock_GetString(ParameterBlock *pb, const char *key, const char *def,
                                      char *out, s32 max);                      /* 0x00142150 */
extern int   ParameterBlock_GetInt(ParameterBlock *pb, const char *key, s32 def, s32 *out); /* 0x001421b0 */
extern int   DataAccess_AddHandle(DataAccess *self, const char *name, s32 archive, s32 offset,
                                  s32 size, s64 *out, s32 growBy);              /* 0x0017f5c0 */
extern int   DataAccess_SetOwner(DataAccess *self, s64 handle, void *owner);    /* 0x00182ca0 */
extern void  DataAccess_DropOwner(DataAccess *self, void *owner);               /* 0x00182cc0 */
extern SoultreeNode *PSXRenderableObject_ctor(SoultreeNode *node, int active);  /* 0x001b10d0 */
extern s32   SoultreeObject_CountNodes(SoultreeObject *self);                   /* 0x00166780 */
extern SoultreeObject *SoultreeObject_FindByName(SoultreeObject *self, const char *name); /* 0x001668b0 */
extern void  SoultreeObject_SetRotation(SoultreeObject *self, const Vec4 *q);   /* 0x00165380 */
extern void  SoultreeObject_GetRotation(SoultreeObject *self, Vec4 *q);         /* 0x00165530 */
extern void  SoultreeObject_GetPosition(SoultreeObject *self, Vec4 *p);         /* 0x00165ad0 */
extern void  SoultreeObject_GetPositionIn(SoultreeObject *self, SoultreeObject *space,
                                          Vec4 *p);                             /* 0x00165af0 */
extern void  SoultreeObject_SetLocal(SoultreeObject *self, const Vec4 *m);      /* 0x00165c70 */
extern void  SoultreeObject_GetLocal(SoultreeObject *self, Vec4 *m);            /* 0x00165ca0 */
extern void  SoultreeObject_SetPosition(SoultreeObject *self, const Vec4 *p);   /* 0x00165800 */
extern void  SoultreeObject_PointToWorld(Vec4 *out, SoultreeObject *self, const Vec4 *p); /* 0x00166370 */
extern void  SoultreeObject_PointToLocal(Vec4 *out, SoultreeObject *self, const Vec4 *p); /* 0x00166510 */
extern Motion *MotionLibrary_LoadControllerMotion(MotionLibrary *self, Character *mc,
                                                  const char *section);         /* 0x001ca7c0 */
extern "C" int   stricmp(const char *a, const char *b);                             /* 0x0036f6b0 */
extern "C" char *strncpy(char *dst, const char *src, u32 n);                        /* 0x00370160 */
extern char *strtok(char *s, const char *delims);                               /* 0x00371398 */
extern char *strupr(char *s);                                                   /* 0x00371948 */
extern void  Quat_Slerp(const Vec4 *a, const Vec4 *b, Vec4 *out, float t);     /* 0x002f8650 */

extern struct DataAccess *g_fileReader;                    /* 0x004975b0 */
extern char  g_geometryPath[];                  /* 0x004068b0 "geometry\" */
extern char  g_animPath[];                      /* 0x00405370 "anim\" */

/* the bone maps' ContainerList copies (ContainerList.h, at the TU's end) */
ContainerList *ContainerList_BoneMap_ctor(ContainerList *self);                 /* 0x00140b30 */
int   ContainerList_BoneMap_Init(ContainerList *self, s32 capacity, s32 growBy); /* 0x00140b60 */
int   ContainerList_BoneMap_Add(ContainerList *self, u8 *item);                 /* 0x00140be0 */
int   ContainerList_BoneMap_RemoveAt(ContainerList *self, s32 i);               /* 0x00140c60 */
u8   *ContainerList_BoneMap_Get(ContainerList *self, s32 i);                    /* 0x00140cc0 */

#define CHARACTER_VTABLE        (Character_vtable)
#define CHARACTER_GO_VTABLE     (Character_vtable_238)   /* its GameObject's */
#define MODEL_SLOT_LOAD         0xa4    /* (const char *name, s32, s32), the vptr at +0x168 */
#define GO_SLOT_RELEASE         0x10    /* 2 */

void  Character_LoadConfig(Character *self, s32 modelArg);
void  Character_LoadModel(Character *self, s32 modelArg);
u8    Character_FindBone(Character *self, const char *name);
CharacterMotion *Character_AddMotion(Character *self, Motion *m);
void  Character_CopyFrom(Character *self, Character *src, s32 modelArg);
void  Character_SavePose(Character *self);
void  Character_ResetPose(Character *self);

/* name upper-cased in place (inlined) */
static inline void Character_Upper(char *s)
{
    for (; *s != 0; s++) {
        char c = *s;

        if (c >= 'a' && c <= 'z')
            *s -= 0x20;
    }
}

/* 0x0013c390 (440 B) node, its siblings, then their subtrees as bones from
   i on; the next index */
s32 Character_MapBones(s32 i, CharacterBone *bones, SoultreeNode *node)
{
    SoultreeNode *s;
    s32 len;

    bones[i].node = node;
    bones[i].flag = 0;
    bones[i].listed = 0;
    Character_Upper(node->name);
    len = strlen(node->name);
    len = (len > 0x31) ? 0x31 : len;
    strncpy(bones[i].name, node->name, len);
    bones[i].name[len] = 0;
    i++;
    for (s = node->next; s != NULL; s = s->next) {
        bones[i].node = s;
        Character_Upper(s->name);
        strcpy(bones[i].name, s->name);
        bones[i].flag = 0;
        bones[i].listed = 0;
        i++;
    }
    if (node->firstChild != NULL)
        i = Character_MapBones(i, bones, node->firstChild);
    for (s = node->next; s != NULL; s = s->next) {
        if (s->firstChild != NULL)
            i = Character_MapBones(i, bones, s->firstChild);
    }
    return i;
}

static const char kBoneNameDelimiters[] = "=, \n";    /* 0x0041eaf8 */

/* 0x0013c550 (532 B) the bone file once: "node=name[,T...]" lines rename
   the listed bones (T: flag set) */
void Character_LoadBones(Character *self)
{
    char line[0x100];
    char *tok, *t;
    s64 f;
    s32 len;
    s32 idx;

    if (self->bonesLoaded)
        return;
    len = strlen(self->directory);
    len = (len > 0xff) ? 0xff : len;
    strncpy(line, self->directory, len);
    line[len] = 0;
    strcat(line, self->boneFile);
    f = File_Open(g_fileReader, line, "r");
    if (f == -1)
        return;
    while (File_Gets(g_fileReader, f, line, 0xff) != NULL) {
        strupr(line);
        idx = Character_FindBone(self, strtok(line, "=,"));
        if (idx == 0xff)
            continue;
        tok = strtok(NULL, kBoneNameDelimiters);
        len = strlen(tok);
        len = (len > 0x31) ? 0x31 : len;
        strncpy(self->bones[idx].name, tok, len);
        self->bones[idx].name[len] = 0;
        self->bones[idx].flag = 0;
        self->bones[idx].listed = 1;
        t = strtok(NULL, "=, \n");
        if (t != NULL) {
            Character_Upper(t);
            if (*t == 'T')
                self->bones[idx].flag = 1;
        }
    }
    File_Close(g_fileReader, f);
    self->bonesLoaded = 1;
}

/* 0x0013c770 (300 B) the mirror file: "a=b" lines pair the bones */
void Character_LoadMirror(Character *self)
{
    char line[0x110];
    s64 f;
    s32 a, b;

    snprintf(line, 0x104, "%s%s", self->directory, self->mirrorFile);
    f = File_Open(g_fileReader, line, "r");
    if (f == -1)
        return;
    self->mirror = (s32 *)Mem_Alloc(self->boneCount * 4, __FILE__, 0x9f);
    while (File_Gets(g_fileReader, f, line, 0xff) != NULL) {
        strupr(line);
        a = Character_FindBone(self, strtok(line, "=,"));
        b = Character_FindBone(self, strtok(NULL, "=, \n"));
        self->mirror[a] = b;
        self->mirror[b] = a;
    }
    File_Close(g_fileReader, f);
}

/* 0x0013c8a0 (164 B) the .mcf's "MOTION 1" .. "MOTION <n>" sections as
   motions; 0 for none */
int Character_LoadMotions(Character *self, s32 n)
{
    char section[0x50];
    Motion *m;
    s32 i;

    self->current = NULL;
    if (n == 0)
        return 0;
    for (i = 0; i < n; i++) {
        snprintf(section, 0x50, "MOTION %i", i + 1);
        m = MotionLibrary_LoadControllerMotion(g_motionLibrary, self, section);
        if (m != NULL)
            Character_AddMotion(self, m);
    }
    return 1;
}

/* 0x0013c950 (448 B, built without optimization); inCharge: the most
   derived class, which builds the virtual base GameObject (active) */
Character *Character_ctor(Character *volatile self, short inCharge, int active)
{
    if (inCharge != 0) {
        { Character * s_ = self; s_->vbase = &s_->go; }
        GameObject_ctor(&self->go, active);
    }
    self->vptr = CHARACTER_VTABLE;
    self->vbase->vptr = CHARACTER_GO_VTABLE;
    { Character * s_ = self; *(s32 *)((u8 *)s_->vbase + 0x30) = (s32)(((u8 *)s_ + 0x238) - (u8 *)s_->vbase); }
    ContainerList_BoneMap_ctor(&self->boneMaps);
    self->field_10 = 1;
    self->mirrorAxis = 0;
    self->motionCount = 0;
    self->current = NULL;
    self->time = 0.0f;
    self->interpolatePosition = 1;
    self->interpolateRotation = 1;
    self->rotType = MOTION_ROT_BYTE_AXIS;
    self->posType = MOTION_POS_BEZIER;
    self->previous = NULL;
    self->blendTime = 0.0f;
    self->blending = 0;
    strcpy(self->name, "");
    strcpy(self->boneFile, "");
    strcpy(self->mirrorFile, "");
    strcpy(self->modelFile, "");
    strcpy(self->directory, "");
    self->bones = NULL;
    self->poses = NULL;
    self->blendRots = NULL;
    self->blendPoss = NULL;
    self->bonesLoaded = 0;
    self->motions = NULL;
    self->mirror = NULL;
    self->hasMirror = 0;
    self->attachmentsOn = 0;
    self->attachmentCount = 0;
    self->attachmentOffsets = NULL;
    self->attachments = NULL;
    self->partialCount = 0;
    self->partialBones = NULL;
    return self;
}

/* 0x0013cb10 (928 B) mcf loaded (modelFile, when given, overrides its
   "SLTFile" and is tried as mcf + modelFile first); a character already
   loaded from the same file and model is copied instead. The GameObject,
   or 0 (released) when the file is missing. */
GameObject *Character_Load(Character *self, const char *mcf, const char *modelFile, s32 a3,
                           s32 t0, s32 modelArg)
{
    char path[0x100], shared[0x108];
    char *p;
    s64 file, handle;
    Character *owner;
    ParameterBlock *pb;
    s32 len;

    file = -1;
    owner = NULL;
    ContainerList_BoneMap_Init(&self->boneMaps, 1, 0x10);
    if (modelFile != NULL) {
        strcpy(path, mcf);
        strcat(path, modelFile);
        if (!File_OpenShared(g_fileReader, path, "rb", &file, (TextureMap **)&owner, 0) &&
            !File_OpenShared(g_fileReader, mcf, "rb", &file, (TextureMap **)&owner, 0)) {
            VIRTUAL_CALL(self->vbase, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(self->vbase);
            return NULL;
        }
    } else {
        if (!File_OpenShared(g_fileReader, mcf, "rb", &file, (TextureMap **)&owner, 0)) {
            VIRTUAL_CALL(self->vbase, vptr, GO_SLOT_RELEASE, void (*)(GameObject *))(self->vbase);
            return NULL;
        }
    }
    if (owner == NULL && modelFile != NULL) {
        DataAccess_AddHandle((DataAccess *)g_fileReader, path, 0, 0, 0, &handle, 0);
        DataAccess_SetOwner((DataAccess *)g_fileReader, handle, self);
        File_Close(g_fileReader, file);
    } else if (owner == NULL) {
        DataAccess_SetOwner((DataAccess *)g_fileReader, file, self);
        File_Close(g_fileReader, file);
    }
    pb = (ParameterBlock *)Mem_New(0x440, __FILE__, 0x161);
    if (pb != NULL)
        pb = (__typeof__(pb))ParameterBlock_ctor(pb);
    self->config = (__typeof__(self->config))pb;
    len = strlen(mcf);
    len = (len > 0x4f) ? 0x4f : len;
    strncpy(self->name, mcf, len);
    self->name[len] = 0;
    ParameterBlock_Open(self->config, mcf, 0);
    ParameterBlock_SelectSection(self->config, "General info");
    if (modelFile != NULL) {
        strcpy(self->modelFile, modelFile);
        self->modelGiven = 1;
    } else {
        ParameterBlock_GetText(self->config, "SLTFile", self->modelFile, -1);
        self->modelGiven = 0;
    }
    if (owner != NULL) {
        /* shared only when its model is the same .slt */
        SplitPath(owner->model->name, NULL, NULL, shared, NULL);
        p = strrchr(shared, '.');
        if (p != NULL)
            strcpy(p, ".slt");
        else
            strcat(shared, ".slt");
        if (stricmp(shared, self->modelFile) != 0)
            owner = NULL;
    }
    if (owner != NULL) {
        Character_CopyFrom(self, owner, modelArg);
        ParameterBlock_dtor(self->config, 1);
        {
            GameObject *g_ = (GameObject *)self;

            if (self != NULL)
                g_ = self->vbase;
            return g_;
        }
    }
    Character_LoadConfig(self, modelArg);
    ParameterBlock_dtor(self->config, 1);
    return GameObject_Self(self->vbase);
}

/* 0x0013ceb0 (652 B) the .mcf's "General info": directories and files,
   the motions' kinds and the mirror axis; then the model, the bones and
   the motions */
void Character_LoadConfig(Character *self, s32 modelArg)
{
    char kind[0x40], axis[0x4c];
    s32 count;

    ParameterBlock_SelectSection(self->config, "General info");
    ParameterBlock_GetString(self->config, "ContentDirectory", "", self->directory, -1);
    if (strlen(self->directory) == 0)
        strcpy(self->directory, g_animPath);
    ParameterBlock_GetString(self->config, "VUTFilename", "\\", self->boneFile, -1);
    if (ParameterBlock_GetString(self->config, "MIRFilename", "\\", self->mirrorFile, -1))
        self->hasMirror = 1;
    else
        self->hasMirror = 0;
    ParameterBlock_GetInt(self->config, "NumberOfMotions", 0, &count);
    ParameterBlock_GetInt(self->config, "InterpolatePosition", 1, &self->interpolatePosition);
    ParameterBlock_GetInt(self->config, "InterpolateRotation", 1, &self->interpolateRotation);
    if (ParameterBlock_GetText(self->config, "RotationType", kind, -1)) {
        if (stricmp(kind, "BYTEAXIS") == 0)
            self->rotType = MOTION_ROT_BYTE_AXIS;
        else if (stricmp(kind, "SHORTAXIS") == 0)
            self->rotType = MOTION_ROT_SHORT_AXIS;
        else
            self->rotType = MOTION_ROT_BYTE_AXIS;
    } else {
        self->rotType = MOTION_ROT_BYTE_AXIS;
    }
    if (ParameterBlock_GetText(self->config, "PositionType", kind, -1)) {
        if (stricmp(kind, "LINEAR") == 0)
            self->posType = MOTION_POS_LINEAR;
        else if (stricmp(kind, "BEZIER") == 0)
            self->posType = MOTION_POS_BEZIER;
        else
            self->posType = MOTION_POS_BEZIER;
    }
    /* the axis read into one buffer and compared in the other (as the
       original): it follows what RotationType/PositionType left */
    if (ParameterBlock_GetText(self->config, "MirrorAxis", axis, -1)) {
        if (stricmp(kind, "XAXIS") == 0)
            self->mirrorAxis = 0;
        else if (stricmp(kind, "YAXIS") == 0)
            self->mirrorAxis = 1;
        else if (stricmp(kind, "ZAXIS") == 0)
            self->mirrorAxis = 2;
    } else {
        self->mirrorAxis = 0;
    }
    Character_LoadModel(self, modelArg);
    Character_SavePose(self);
    Character_LoadMotions(self, count);
    Character_ResetPose(self);
}

/* 0x0013d140 (596 B) vtable slot 0; flag non-zero: the GameObject too
   (above 0: deleted) */
Character *Character_dtor(Character *self, short flag)
{
    s32 i;

    if (self != NULL) {
        self->vptr = CHARACTER_VTABLE;
        self->vbase->vptr = CHARACTER_GO_VTABLE;
        *(s32 *)((u8 *)self->vbase + 0x30) = (s32)((u8 *)self + 0x238) - (s32)self->vbase;
        self->current = NULL;
        if (self->mirror != NULL)
            Mem_FreeUntagged(self->mirror);
        if (self->poses != NULL)
            Mem_Free(self->poses, __FILE__, 0x1ee);
        if (self->blendRots != NULL)
            Mem_Free(self->blendRots, __FILE__, 0x1f1);
        if (self->blendPoss != NULL)
            Mem_Free(self->blendPoss, __FILE__, 0x1f5);
        if (self->motions != NULL) {
            for (i = self->motionCount - 1; i >= 0; i--)
                MotionLibrary_Release(g_motionLibrary, self->motions[i].motion);
            Mem_Free(self->motions, __FILE__, 0x205);
        }
        while (self->boneMaps.count != 0) {
            Mem_Free(ContainerList_BoneMap_Get(&self->boneMaps, 0), __FILE__, 0x209);
            ContainerList_BoneMap_RemoveAt(&self->boneMaps, 0);
        }
        if (self->attachments != NULL) {
            for (i = 0; i < self->attachmentCount; i++)
                Mem_Delete(self->attachments[i]);
            Mem_Free(self->attachments, __FILE__, 0x211);
            self->attachments = NULL;
        }
        self->attachmentCount = 0;
        if (self->attachmentOffsets != NULL)
            Mem_Free(self->attachmentOffsets, __FILE__, 0x217);
        if (self->partialBones != NULL) {
            Mem_Free(self->partialBones, __FILE__, 0x21b);
            self->partialBones = NULL;
        }
        if (self->bones != NULL)
            Mem_FreeUntagged(self->bones);
        DataAccess_DropOwner((DataAccess *)g_fileReader, self);
        {   /* the list's dtor, inlined */
            ContainerList *l_ = &self->boneMaps;

            if (l_ != NULL)
                Mem_FreeUntagged(self->boneMaps.items);
        }
        if (flag)
            GameObject_dtor(&self->go, 0);
        if (flag > 0)
            Mem_Delete(self);
    }
    return self;
}

/* 0x0013d3a0 (440 B) the model: directory + modelFile (the geometry path
   off meanwhile), or the given file as it is; its nodes mapped as bones,
   the mirror and bone files read */
void Character_LoadModel(Character *self, s32 modelArg)
{
    char path[0x110], saved[0x110];
    SoultreeNode *m;
    s32 len;

    if (!self->modelGiven) {
        strcpy(saved, g_geometryPath);
        g_geometryPath[0] = 0;
        len = strlen(self->directory);
        len = (len > 0x103) ? 0x103 : len;
        strncpy(path, self->directory, len);
        path[len] = 0;
        strcat(path, self->modelFile);
    } else {
        saved[0] = 0;
        len = strlen(self->modelFile);
        len = (len > 0x103) ? 0x103 : len;
        strncpy(path, self->modelFile, len);
        path[len] = 0;
    }
    m = (SoultreeNode *)Mem_New(0x1d0, __FILE__, 0x235);
    if (m != NULL)
        m = (__typeof__(m))PSXRenderableObject_ctor(m, self->vbase->flags & 1);
    self->model = (__typeof__(self->model))m;
    VIRTUAL_CALL(self->model, vptr, MODEL_SLOT_LOAD, void (*)(SoultreeNode *, const char *, s32, s32))(
        self->model, path, 1, modelArg);
    {
        __typeof__(self->model) m = self->model;
        GameObject *g = (GameObject *)m;

        if (m != NULL)
            g = &m->go;
        GameObject_AddChild(self->vbase, g, 0);
    }
    self->boneCount = SoultreeObject_CountNodes(self->model) - 1;
    self->bones = (CharacterBone *)Mem_Alloc(self->boneCount << 6, __FILE__, 0x23a);
    Character_MapBones(0, self->bones, self->model->firstChild);
    if (self->hasMirror)
        Character_LoadMirror(self);
    Character_LoadBones(self);
    if (!self->modelGiven)
        strcpy(g_geometryPath, saved);
}

/* 0x0013d560 (128 B) the bone named name, 0xff when there is none */
u8 Character_FindBone(Character *self, const char *name)
{
    s32 i;

    for (i = 0; i != self->boneCount; i++) {
        if (stricmp(self->bones[i].name, name) == 0)
            return (u8)i;
    }
    return 0xff;
}

/* 0x0013d5e0 (436 B) m's entry, added when new: its bone map (its tracks'
   names looked up; without names track i is bone i) and a reference */
CharacterMotion *Character_AddMotion(Character *self, Motion *m)
{
    CharacterMotion *e;
    u8 *map;
    s32 i;

    for (i = 0; i < self->motionCount; i++) {
        if (self->motions[i].motion == m)
            return &self->motions[i];
        if (stricmp(self->motions[i].motion->name, m->name) == 0)
            break;
    }
    if (!(m->nameCount < 1))
        {
        map = (u8 *)Mem_AllocTemp(m->nameCount, __FILE__, 0x277);
        for (i = 0; i < m->nameCount; i++)
            map[i] = Character_FindBone(self, m->names[i]);
    }
    else
        {
        map = (u8 *)Mem_AllocTemp(self->boneCount, __FILE__, 0x27e);
        for (i = 0; i < self->boneCount; i++)
            map[i] = (u8)i;
    }
    ContainerList_BoneMap_Add(&self->boneMaps, map);
    m->refCount++;
    self->motions = (CharacterMotion *)Mem_Realloc(self->motions, (self->motionCount + 1) *
                                                   sizeof(CharacterMotion), __FILE__, 0x288);
    e = &self->motions[self->motionCount];
    e->boneMap = map;
    e->motion = m;
    self->motionCount++;
    return &self->motions[self->motionCount - 1];
}

/* --------------------------------------------------------------- part 2 */

void  Character_BlendMotions(Character *self, const s32 *skip, int mirrored, float k);
void  Character_BlendFromPose(Character *self, const s32 *skip, int mirrored, const Vec4 *rots,
                              const Vec4 *poss, float k);

/* the position blend's vectors: three components and w = 1, each
   operation's result constructed in place (returned by value) */
struct MotnVec {
    float x, y, z, w;
    MotnVec(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
        w = 1.0f;
    }
} __attribute__((aligned(16)));

static inline MotnVec Motn_Sub(const Vec4 &a, const Vec4 &b)
{
    return MotnVec(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline MotnVec Motn_Sub(const Vec4 &a, const MotnVec &b)
{
    return MotnVec(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline MotnVec Motn_Scale(float s, const MotnVec &v)
{
    return MotnVec(s * v.x, s * v.y, s * v.z);
}

static inline MotnVec Motn_Scale(float s, const Vec4 &v)
{
    return MotnVec(s * v.x, s * v.y, s * v.z);
}

static inline void Motn_AddTo(Vec4 *o, const MotnVec &d)
{
    o->x += d.x;
    o->y += d.y;
    o->z += d.z;
}

static inline MotnVec Motn_Add(const Vec4 &a, const MotnVec &b)
{
    return MotnVec(a.x + b.x, a.y + b.y, a.z + b.z);
}

/* a mirrored rotation: q's axis turned about the mirror plane (inlined) */
static inline void Character_MirrorRotation(Character *self, Vec4 *q)
{
    s32 axis = self->mirrorAxis;
    Vec4 v;

    {
        Vec4 t_;

        VEC4_SET(&t_, q->y, q->z, q->w, 1.0f);          /* (q is w, x, y, z) */
        v = t_;
    }
    if (axis == 0)
        v.x = -v.x;
    else if (axis == 1)
        v.y = -v.y;
    else if (axis == 2)
        v.z = -v.z;
    q->y = -v.x;
    q->z = -v.y;
    q->w = -v.z;
}

/* a mirrored position for the bone opposite (parent's frame): reflected
   in the model's frame (inlined) */
static inline void Character_MirrorPosition(Character *self, SoultreeNode *parent, Vec4 *p)
{
    s32 axis = self->mirrorAxis;
    SoultreeNode *model = self->model;
    Vec4 t0, t1, t2, t3;

    SoultreeObject_PointToWorld(&t0, parent, p);
    *p = t0;
    SoultreeObject_PointToLocal(&t1, model, p);
    *p = t1;
    if (axis == 0)
        p->x = -p->x;
    else if (axis == 1)
        p->y = -p->y;
    else if (axis == 2)
        p->z = -p->z;
    SoultreeObject_PointToWorld(&t2, model, p);
    *p = t2;
    SoultreeObject_PointToLocal(&t3, parent, p);
    *p = t3;
}

/* x eased from lo to hi (lo below, hi above; 3t^2 - 2t^3 between) (inlined) */
static inline float Motn_Ease(float x, float lo, float hi)
{
    if (x < lo)
        return lo;
    if (!(x < hi))
        return hi;
    x = (x - lo) / (hi - lo);
    return (3.0f - 2.0f * x) * (x * x);
}

/* 0x0013d7a0 (1432 B) the current motion advanced by dt (a looping one
   wraps, another ends: stopped) and posed - its tracks onto the bones
   (mirrored onto the opposite bones), skipping those skip marks - or,
   while blending, eased (smoothstep) from the previous motion or the
   saved pose */
void Character_Update(Character *self, float dt, int mirrored, const s32 *skip)
{
    static s32 s_unused = -1;                   /* 0x004860e0, guarded */
    Motion *m;
    Vec4 q, p;
    float u, k;
    s32 i, finished;
    s32 b;

    (void)s_unused;
    finished = 0;
    if (self->field_10 != 0 || self->current == NULL)
        return;
    self->time = self->time + dt;
    m = self->current->motion;
    if (Motion_IsPast(m, self->time)) {
        if (m->looping)
            self->time -= m->duration;
        else
            finished = 1;
    }
    if (!self->blending) {
        for (i = 0; i < m->rotCount; i++) {
            b = self->current->boneMap[m->rotations[i]->field_0];
            if (skip != NULL && skip[b] != 0)
                continue;
            VIRTUAL_CALL(m->rotations[i], vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
                m->rotations[i], self->time, &q);
            if (mirrored) {
                Character_MirrorRotation(self, &q);
                SoultreeObject_SetRotation(self->bones[self->mirror[b]].node, &q);
            } else {
                SoultreeObject_SetRotation(self->bones[b].node, &q);
            }
        }
        for (i = 0; i < m->posCount; i++) {
            b = self->current->boneMap[m->positions[i]->field_0];
            if (skip != NULL && skip[b] != 0)
                continue;
            VU0_SET_DEFAULT(&p);
            VIRTUAL_CALL(m->positions[i], vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
                m->positions[i], self->time, &p);
            if (mirrored) {
                Character_MirrorPosition(self, self->bones[self->mirror[b]].node->parent, &p);
                SoultreeObject_SetPosition(self->bones[self->mirror[b]].node, &p);
            } else {
                SoultreeObject_SetPosition(self->bones[b].node, &p);
            }
        }
    } else {
        self->blendTime = self->blendTime + dt;
        k = ((self->blendTime - self->blendStart) - dt) / self->blendLength;
        k = Motn_Ease(k, 0.0f, 1.0f);
        if (self->previous != NULL)
            Character_BlendMotions(self, skip, mirrored, k);
        else
            Character_BlendFromPose(self, skip, mirrored, NULL, NULL, k);
        if (self->attachmentsOn) {
            s32 j;

            for (j = 0; j < self->attachmentCount; j++)
                IKChain_Solve((IKChain *)self->attachments[j], &self->attachmentOffsets[j]);
        }
    }
    if (!(self->blendTime < self->blendEnd)) {
        self->blending = 0;
        self->blendTime = 0.0f;
    }
    if (finished) {
        self->field_10 = 1;
        self->time = 0.0f;
        self->blendTime = 0.0f;
    }
}

static V4 s_origin = V4(0.0f, 0.0f, 0.0f, 1.0f);     /* 0x004860a0 (static initializer
                                                           0x44cbc0; the axes after it
                                                           not used) */
static V4 s_axisX = V4(1.0f, 0.0f, 0.0f, 1.0f);     /* 0x004860b0 (not used) */
static V4 s_axisY = V4(0.0f, 1.0f, 0.0f, 1.0f);     /* 0x004860c0 (not used) */
static V4 s_axisZ = V4(0.0f, 0.0f, 1.0f, 1.0f);     /* 0x004860d0 (not used) */

/* (0, 0, 0, 1), a Vec4's default (inlined) */
static inline void Vec4_Default(Vec4 *v)
{
    VU0_SET_DEFAULT(v);
}

void  Character_AccumulateAttachments(Character *self, CharacterMotion *e, float t,
                                      const s32 *skip, float weight, int mirrored);
void  Character_ApplyPartialPose(Character *self, const Vec4 *rots, const Vec4 *poss, float k);

/* 0x0013dd40 (1336 B) the current motion (k) blended with the previous
   (1 - k), track by track (the two alike), rotations slerped */
void Character_BlendMotions(Character *self, const s32 *skip, int mirrored, float k)
{
    Vec4 a, b, p, q;
    s32 i;
    s32 bone;

    if (self->attachmentsOn) {
        s32 j;

        for (j = 0; j < self->attachmentCount; j++)
            self->attachmentOffsets[j] = s_origin;
        Character_AccumulateAttachments(self, self->current, self->time, skip, k, mirrored);
        Character_AccumulateAttachments(self, self->previous, self->blendTime, skip, 1.0f - k,
                                        mirrored);
    }
    for (i = 0; i < self->current->motion->rotCount; i++) {
        bone = self->current->boneMap[self->current->motion->rotations[i]->field_0];
        if (skip != NULL && skip[bone] != 0)
            continue;
        VIRTUAL_CALL(self->current->motion->rotations[i], vptr, ROT_SLOT_EVALUATE,
                     void (*)(KeyFrameController *, float, Vec4 *))(self->current->motion->rotations[i],
                                                                    self->time, &a);
        VIRTUAL_CALL(self->previous->motion->rotations[i], vptr, ROT_SLOT_EVALUATE,
                     void (*)(KeyFrameController *, float, Vec4 *))(self->previous->motion->rotations[i],
                                                                    self->blendTime, &b);
        Quat_Slerp(&b, &a, &a, k);
        if (mirrored) {
            Character_MirrorRotation(self, &a);
            SoultreeObject_SetRotation(self->bones[self->mirror[bone]].node, &a);
        } else {
            SoultreeObject_SetRotation(self->bones[bone].node, &a);
        }
    }
    for (i = 0; i < self->current->motion->posCount; i++) {
        bone = self->current->boneMap[self->current->motion->positions[i]->field_0];
        if (skip != NULL && skip[bone] != 0)
            continue;
        Vec4_Default(&p);
        VIRTUAL_CALL(self->current->motion->positions[i], vptr, POS_SLOT_EVALUATE,
                     void (*)(KeyFrameController *, float, Vec4 *))(self->current->motion->positions[i],
                                                                    self->time, &p);
        Vec4_Default(&q);
        VIRTUAL_CALL(self->previous->motion->positions[i], vptr, POS_SLOT_EVALUATE,
                     void (*)(KeyFrameController *, float, Vec4 *))(self->previous->motion->positions[i],
                                                                    self->blendTime, &q);
        p = Vec4Sum(p, Vec4Scaled(Vec4Diff(q, p), 1.0f - k));
        if (mirrored) {
            Character_MirrorPosition(self, self->bones[self->mirror[bone]].node->parent, &p);
            SoultreeObject_SetPosition(self->bones[self->mirror[bone]].node, &p);
        } else {
            SoultreeObject_SetPosition(self->bones[bone].node, &p);
        }
    }
}

/* 0x0013e280 (1756 B) the current motion (k) blended with a pose (1 - k):
   rots/poss, else the one saved to blend from (mirrored first when the
   motion is) */
void Character_BlendFromPose(Character *self, const s32 *skip, int mirrored, const Vec4 *rots,
                             const Vec4 *poss, float k)
{
    const Vec4 *src;
    s32 i;
    s32 j;
    s32 bone;

    if (self->attachmentsOn) {
        s32 n;

        for (n = 0; n < self->attachmentCount; n++)
            self->attachmentOffsets[n] = s_origin;
        Character_AccumulateAttachments(self, self->current, self->time, skip, k, mirrored);
        Character_ApplyPartialPose(self, NULL, NULL, 1.0f - k);
    }
    for (j = 0; j < self->current->motion->rotCount; j++) {
        Vec4 a, b;

        bone = self->current->boneMap[self->current->motion->rotations[j]->field_0];
        if (skip != NULL && skip[bone] != 0)
            continue;
        VIRTUAL_CALL(self->current->motion->rotations[j], vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            self->current->motion->rotations[j], self->time, &a);
        src = (rots != NULL) ? &rots[bone] : &self->blendRots[bone];
        b.x = src->x;                           /* (member by member) */
        b.y = src->y;
        b.z = src->z;
        b.w = src->w;
        if (mirrored)
            Character_MirrorRotation(self, &b);
        Quat_Slerp(&b, &a, &a, k);
        if (mirrored) {
            Character_MirrorRotation(self, &a);
            SoultreeObject_SetRotation(self->bones[self->mirror[bone]].node, &a);
        } else {
            SoultreeObject_SetRotation(self->bones[bone].node, &a);
        }
    }
    for (i = 0; i < self->current->motion->posCount; i++) {
        Vec4 a, b;

        bone = self->current->boneMap[self->current->motion->positions[i]->field_0];
        if (skip != NULL && skip[bone] != 0)
            continue;
        Vec4_Default(&a);
        VIRTUAL_CALL(self->current->motion->positions[i], vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            self->current->motion->positions[i], self->time, &a);
        Vec4_Default(&b);
        b = *((poss != NULL) ? &poss[bone] : &self->blendPoss[bone]);
        if (mirrored)
            Character_MirrorPosition(self, self->bones[self->mirror[bone]].node->parent, &b);
        a = Vec4Sum(a, Vec4Scaled(Vec4Diff(b, a), 1.0f - k));
        if (mirrored) {
            Character_MirrorPosition(self, self->bones[self->mirror[bone]].node->parent, &a);
            SoultreeObject_SetPosition(self->bones[self->mirror[bone]].node, &a);
        } else {
            SoultreeObject_SetPosition(self->bones[bone].node, &a);
        }
    }
}

/* 0x0013e960 (112 B) the saved pose back on the bones */
void Character_ResetPose(Character *self)
{
    s32 i;

    for (i = 0; i < self->boneCount; i++)
        SoultreeObject_SetLocal(self->bones[i].node, self->poses[i]);
}

/* 0x0013e9d0 (144 B) the bones' local matrices saved */
void Character_SavePose(Character *self)
{
    s32 i;

    if (self->poses == NULL)
        self->poses = (Vec4 (*)[4])Mem_AllocTemp(self->boneCount << 6, __FILE__, 0x366);
    for (i = 0; i < self->boneCount; i++)
        SoultreeObject_GetLocal(self->bones[i].node, self->poses[i]);
}

/* 0x0013ea60 (228 B) the bones' rotations and positions saved to blend
   from */
void Character_SaveBlendSource(Character *self)
{
    s32 i;

    if (self->blendRots == NULL)
        self->blendRots = (Vec4 *)Mem_AllocTemp(self->boneCount << 4, __FILE__, 0x371);
    if (self->blendPoss == NULL)
        self->blendPoss = (Vec4 *)Mem_AllocTemp(self->boneCount << 4, __FILE__, 0x374);
    for (i = 0; i < self->boneCount; i++) {
        SoultreeObject_GetRotation(self->bones[i].node, &self->blendRots[i]);
        SoultreeObject_GetPosition(self->bones[i].node, &self->blendPoss[i]);
    }
}

/* 0x0013eb50 (76 B) m's entry, or NULL */
CharacterMotion *Character_FindEntry(Character *self, Motion *m)
{
    s32 i;

    for (i = 0; i < self->motionCount; i++) {
        if (self->motions[i].motion == m)
            return &self->motions[i];
    }
    return NULL;
}

void  Character_SetMotion(Character *self, CharacterMotion *e);

/* 0x0013eba0 (80 B) the motion named name played from its start */
void Character_PlayByName(Character *self, const char *name)
{
    CharacterMotion *e;

    e = Character_FindEntry(self, MotionLibrary_Find(g_motionLibrary, name, 1));
    if (e != NULL)
        Character_SetMotion(self, e);
}

/* 0x0013ebf0 (20 B) e from its start, no blend */
void Character_SetMotion(Character *self, CharacterMotion *e)
{
    self->field_10 = 0;
    self->current = e;
    self->blending = 0;
    self->time = 0.0f;
}

void  Character_BlendToTime(Character *self, CharacterMotion *e, int keepPhase, float blend);

/* 0x0013ec10 (12 B) e blended in over its transition time */
void Character_BlendTo(Character *self, CharacterMotion *e, int keepPhase)
{
    Character_BlendToTime(self, e, keepPhase, e->motion->transitionTime);
}

/* 0x0013ec20 (240 B) e blended in over blend (0: at once), from the
   current motion or, with none or a blend under way, from the pose saved
   now; keepPhase: at the same fraction of its length */
void Character_BlendToTime(Character *self, CharacterMotion *e, int keepPhase, float blend)
{
    float t;                                    /* (set and used with keepPhase) */

    if (keepPhase)
        t = e->motion->duration * (self->time / self->current->motion->duration);
    if (blend != 0.0f)
        {
        self->blendStart = self->time;
        self->blendTime = self->time;
        self->blendEnd = self->time + blend;
        self->blendLength = blend;
        self->previous = self->current;
        if (self->previous == NULL || self->blending) {
            self->previous = NULL;
            Character_SaveBlendSource(self);
        }
        Character_SetMotion(self, e);
        self->blending = 1;
    }
    else
        {
        Character_SetMotion(self, e);
    }
    if (keepPhase)
        self->time = t;
}

/* 0x0013ed10 (1300 B) e posed at phase (0..1 of its length), not played
   (current cleared); the bones skip marks left; eased by blend toward rots
   and poss, else the pose saved to blend from */
void Character_PoseAt(Character *self, CharacterMotion *e, int mirrored, const s32 *skip,
                      const Vec4 *rots, const Vec4 *poss, float phase, float blend)
{
    Vec4 q;
    Vec4 src;
    Vec4 p;
    Vec4 s;
    float t;
    Motion *m;
    const Vec4 *from;

    self->current = NULL;
    t = phase * e->motion->duration;
    for (s32 i = 0; i < e->motion->rotCount; i++) {
        s32 b, bone;

        b = e->boneMap[e->motion->rotations[i]->field_0];
        if (skip != NULL && skip[b] != 0)
            continue;
        VIRTUAL_CALL(e->motion->rotations[i], vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, Vec4 *, float))(
            e->motion->rotations[i], &q, t);
        if (mirrored) {
            Character_MirrorRotation(self, &q);
            bone = self->mirror[b];
        } else {
            bone = b;
        }
        if (blend > 0.0f && (self->blendRots != NULL || rots != NULL)) {
            from = (rots != NULL) ? &rots[bone] : &self->blendRots[bone];
            src.x = from->x;                    /* (member by member) */
            src.y = from->y;
            src.z = from->z;
            src.w = from->w;
            Quat_Slerp(&q, &src, &q, blend);
        }
        SoultreeObject_SetRotation(self->bones[bone].node, &q);
    }
    for (s32 i = 0; i < e->motion->posCount; i++) {
        s32 b, bone;

        b = e->boneMap[e->motion->positions[i]->field_0];
        if (skip != NULL && skip[b] != 0)
            continue;
        Vec4_Default(&p);
        VIRTUAL_CALL(e->motion->positions[i], vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            e->motion->positions[i], t, &p);
        if (mirrored) {
            Character_MirrorPosition(self, self->bones[self->mirror[b]].node->parent, &p);
            bone = self->mirror[b];
        } else {
            bone = b;
        }
        if (blend > 0.0f && (self->blendPoss != NULL || poss != NULL)) {
            Vec4_Default(&s);
            s = *((poss != NULL) ? &poss[bone] : (const Vec4 *)&self->blendPoss[bone]);
            p = Vec4Sum(p, Vec4Scaled(Vec4Diff(s, p), blend));
        }
        SoultreeObject_SetPosition(self->bones[bone].node, &p);
    }
}

/* 0x0013f230 (1592 B) a and b (alike, track by track) posed at phase of
   a's length and mixed (mix 1: a), then eased as PoseAt */
void Character_PoseMixAt(Character *self, CharacterMotion *a, CharacterMotion *b, int mirrored,
                         const Vec4 *rots, const Vec4 *poss, float phase, float mix,
                         float blend)
{
    static s32 s_unused = -1;                   /* 0x004860e8, guarded */
    KeyFrameController *track;
    Vec4 qa, qb, pa, pb;
    float t;
    s32 i;
    const Vec4 *s;

    (void)s_unused;
    self->current = NULL;
    t = a->motion->duration * phase;
    for (i = 0; i < a->motion->rotCount; i++) {
        s32 bone;

        track = a->motion->rotations[i];
        VIRTUAL_CALL(track, vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &qa);
        track = b->motion->rotations[i];
        VIRTUAL_CALL(track, vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &qb);
        Quat_Slerp(&qb, &qa, &qb, mix);
        if (mirrored) {
            Character_MirrorRotation(self, &qb);
            bone = self->mirror[a->boneMap[a->motion->rotations[i]->field_0]];
        } else {
            bone = a->boneMap[a->motion->rotations[i]->field_0];
        }
        if (blend > 0.0f && (self->blendRots != NULL || rots != NULL)) {
            s = (rots != NULL) ? &rots[bone] : &self->blendRots[bone];
            qa.x = s->x;                        /* (member by member, into qa) */
            qa.y = s->y;
            qa.z = s->z;
            qa.w = s->w;
            Quat_Slerp(&qb, &qa, &qb, blend);
        }
        SoultreeObject_SetRotation(self->bones[bone].node, &qb);
    }
    for (i = 0; i < a->motion->posCount; i++) {
        s32 bone;

        Vec4_Default(&pa);
        track = a->motion->positions[i];
        VIRTUAL_CALL(track, vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &pa);
        Vec4_Default(&pb);
        track = b->motion->positions[i];
        VIRTUAL_CALL(track, vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &pb);
        pa = Vec4Diff(pb, Vec4Scaled(Vec4Diff(pb, pa), mix));
        if (mirrored) {
            bone = self->mirror[a->boneMap[a->motion->positions[i]->field_0]];
            Character_MirrorPosition(self, self->bones[bone].node->parent, &pa);
        } else {
            bone = a->boneMap[a->motion->positions[i]->field_0];
        }
        if (blend > 0.0f && (self->blendPoss != NULL || poss != NULL)) {
            pb = *((poss != NULL) ? &poss[bone] : (const Vec4 *)&self->blendPoss[bone]);
            pa = Vec4Sum(pa, Vec4Scaled(Vec4Diff(pb, pa), blend));
        }
        SoultreeObject_SetPosition(self->bones[bone].node, &pa);
    }
}

/* 0x0013f870 (2140 B) four motions (alike) posed at phase of a's length:
   a with b and c with d mixed by mixAB, the two by mixAC (1: a's pair),
   then eased as PoseAt */
void Character_PoseMix4At(Character *self, CharacterMotion *a, CharacterMotion *b,
                          CharacterMotion *c, CharacterMotion *d, int mirrored, const Vec4 *rots,
                          const Vec4 *poss, float phase, float mixAB, float mixAC, float blend)
{
    static s32 s_unused = -1;                   /* 0x004860f0, guarded */
    KeyFrameController *track;
    Vec4 qab, qcd, q, q1, q2, pab, pcd, p, p1, p2;
    float t;
    s32 i;
    const Vec4 *s;

    (void)s_unused;
    self->current = NULL;
    t = a->motion->duration * phase;
    for (i = 0; i < a->motion->rotCount; i++) {
        s32 bone;

        track = a->motion->rotations[i];
        VIRTUAL_CALL(track, vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &q1);
        track = b->motion->rotations[i];
        VIRTUAL_CALL(track, vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &q2);
        Quat_Slerp(&q2, &q1, &qab, mixAB);
        track = c->motion->rotations[i];
        VIRTUAL_CALL(track, vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &q1);
        track = d->motion->rotations[i];
        VIRTUAL_CALL(track, vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &q2);
        Quat_Slerp(&q2, &q1, &qcd, mixAB);
        Quat_Slerp(&qcd, &qab, &q, mixAC);
        if (mirrored) {
            Character_MirrorRotation(self, &q);
            bone = self->mirror[a->boneMap[a->motion->positions[i]->field_0]];  /* (positions: as the original) */
        } else {
            bone = a->boneMap[a->motion->rotations[i]->field_0];
        }
        if (blend > 0.0f && (self->blendRots != NULL || rots != NULL)) {
            s = (rots != NULL) ? &rots[bone] : &self->blendRots[bone];
            q1.x = s->x;                        /* (member by member, into q1) */
            q1.y = s->y;
            q1.z = s->z;
            q1.w = s->w;
            Quat_Slerp(&q, &q1, &q, blend);
        }
        SoultreeObject_SetRotation(self->bones[bone].node, &q);
    }
    for (i = 0; i < a->motion->posCount; i++) {
        s32 bone;

        Vec4_Default(&pab);
        Vec4_Default(&pcd);
        Vec4_Default(&p);
        Vec4_Default(&p1);
        Vec4_Default(&p2);
        track = a->motion->positions[i];
        VIRTUAL_CALL(track, vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &p1);
        track = b->motion->positions[i];
        VIRTUAL_CALL(track, vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &p2);
        pab = Vec4Diff(p2, Vec4Scaled(Vec4Diff(p2, p1), mixAB));
        track = c->motion->positions[i];
        VIRTUAL_CALL(track, vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &p1);
        track = d->motion->positions[i];
        VIRTUAL_CALL(track, vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &p2);
        pcd = Vec4Diff(p2, Vec4Scaled(Vec4Diff(p2, p1), mixAB));
        p = Vec4Diff(pcd, Vec4Scaled(Vec4Diff(pcd, pab), mixAC));
        if (mirrored) {
            bone = self->mirror[a->boneMap[a->motion->positions[i]->field_0]];
            Character_MirrorPosition(self, self->bones[bone].node->parent, &p);
        } else {
            bone = a->boneMap[a->motion->positions[i]->field_0];
        }
        if (blend > 0.0f && (self->blendPoss != NULL || poss != NULL)) {
            p2 = *((poss != NULL) ? &poss[bone] : (const Vec4 *)&self->blendPoss[bone]);
            p = Vec4Sum(p, Vec4Scaled(Vec4Diff(p2, p), blend));
        }
        SoultreeObject_SetPosition(self->bones[bone].node, &p);
    }
}

/* 0x001400d0 (504 B) a copy of src (loaded from the same file): its
   motions (referenced again; the bone maps shared), settings and pose; the
   model loaded anew */
void Character_CopyFrom(Character *self, Character *src, s32 modelArg)
{
    s32 i, len = 0x50;                              /* sizeof modelFile, then the length kept */
    s32 n;

    n = strlen(src->modelFile);
    if (len - 1 < n)
        n = len - 1;
    len = n;
    strncpy(self->modelFile, src->modelFile, len);
    self->modelFile[len] = 0;
    self->field_10 = src->field_10;
    self->motionCount = src->motionCount;
    if (self->motionCount > 0) {
        self->motions = (CharacterMotion *)Mem_AllocTemp(self->motionCount << 3, __FILE__,
                                                         0x56e);
        memcpy(self->motions, src->motions, self->motionCount << 3);
        for (i = 0; i < self->motionCount; i++)
            self->motions[i].motion->refCount++;
    }
    self->current = src->current;
    if (self->current != NULL)
        self->current = Character_FindEntry(self, self->current->motion);
    self->blendTime = src->blendTime;
    self->blending = src->blending;
    strcpy(self->name, src->name);
    strcpy(self->boneFile, src->boneFile);
    strcpy(self->mirrorFile, src->mirrorFile);
    strcpy(self->directory, src->directory);
    Character_LoadModel(self, modelArg);
    if (self->poses == NULL)
        self->poses = (Vec4 (*)[4])Mem_AllocTemp(self->boneCount << 6, __FILE__, 0x587);
    for (i = 0; i < self->boneCount; i++) {
        VU0_MATCOPY_S(self->poses[i], src->poses[i]);
    }
    self->bonesLoaded = 1;
    Character_ResetPose(self);
}

/* 0x001402d0 (136 B) a new per-bone mask, every entry value */
void Character_MakeMask(Character *self, s32 **mask, s32 value)
{
    s32 i;

    *mask = (s32 *)Mem_AllocTemp(self->boneCount << 2, __FILE__, 0x5b4);
    for (i = 0; i < self->boneCount; i++)
        (*mask)[i] = value;
}

/* 0x00140360 (140 B) the mask's entry of the node named name set */
void Character_SetMaskBone(Character *self, s32 *mask, const char *name, s32 value)
{
    SoultreeObject *node;
    s32 i;

    node = SoultreeObject_FindByName(self->model, name);
    for (i = 0; i < self->boneCount; i++) {
        if (self->bones[i].node == node) {
            mask[i] = value;
            return;
        }
    }
}

/* the index of bone b among the partial bones, -1 when not there
   (inlined; the callers drop it: a dead store before the break is what
   leaves the original's bne/b pair) */
static inline s32 Character_PartialIndex(Character *self, s32 b)
{
    s32 j;

    s32 r = -1;

    for (j = 0; j < self->partialCount; j++) {
        if (b == (u32)self->partialBones[j]) {
            r = j;
            break;
        }
    }
    return r;
}

/* 0x001403f0 (1256 B) e posed at t (as Update) and each attachment's
   position added, by weight, to its offset */
void Character_AccumulateAttachments(Character *self, CharacterMotion *e, float t,
                                     const s32 *skip, float weight, int mirrored)
{
    s32 i;
    KeyFrameController *track;
    Vec4 q;
    Vec4 p;
    Vec4 v;
    s32 b;

    for (i = 0; i < e->motion->rotCount; i++) {
        b = e->boneMap[e->motion->rotations[i]->field_0];
        if (skip != NULL && skip[b] != 0)
            continue;
        Character_PartialIndex(self, b);
        track = e->motion->rotations[i];
        VIRTUAL_CALL(track, vptr, ROT_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &q);
        if (mirrored) {
            Character_MirrorRotation(self, &q);
            SoultreeObject_SetRotation(self->bones[self->mirror[b]].node, &q);
        } else {
            SoultreeObject_SetRotation(self->bones[b].node, &q);
        }
    }
    for (i = 0; i < e->motion->posCount; i++) {
        b = e->boneMap[e->motion->positions[i]->field_0];
        if (skip != NULL && skip[b] != 0)
            continue;
        Character_PartialIndex(self, b);
        Vec4_Default(&p);
        track = e->motion->positions[i];
        VIRTUAL_CALL(track, vptr, POS_SLOT_EVALUATE, void (*)(KeyFrameController *, float, Vec4 *))(
            track, t, &p);
        if (mirrored) {
            Character_MirrorPosition(self, self->bones[self->mirror[b]].node->parent, &p);
            SoultreeObject_SetPosition(self->bones[self->mirror[b]].node, &p);
        } else {
            SoultreeObject_SetPosition(self->bones[b].node, &p);
        }
    }
    for (i = 0; i < self->attachmentCount; i++) {
        Vec4_Default(&v);
        SoultreeObject_GetPositionIn(*(SoultreeObject **)((u8 *)self->attachments[i] + 8), NULL,
                                     &v);
        Motn_AddTo(&self->attachmentOffsets[i], Motn_Scale(weight, v));
    }
}

/* 0x001408e0 (592 B) the partial bones set from rots/poss (else the pose
   saved to blend from) and the attachments' positions added, by k, to
   their offsets */
void Character_ApplyPartialPose(Character *self, const Vec4 *rots, const Vec4 *poss, float k)
{
    Vec4 v, d;
    Vec4 *o;
    s32 i;

    if (rots != NULL) {
        for (i = 0; i < self->partialCount; i++) {
            SoultreeObject_SetRotation(self->bones[self->partialBones[i]].node, &rots[self->partialBones[i]]);
        }
    } else if (self->blendRots != NULL) {
        for (i = 0; i < self->partialCount; i++) {
            SoultreeObject_SetRotation(self->bones[self->partialBones[i]].node, &self->blendRots[self->partialBones[i]]);
        }
    }
    if (poss != NULL) {
        for (i = 0; i < self->partialCount; i++) {
            SoultreeObject_SetPosition(self->bones[self->partialBones[i]].node, &poss[self->partialBones[i]]);
        }
    } else if (self->blendPoss != NULL) {
        for (i = 0; i < self->partialCount; i++) {
            SoultreeObject_SetPosition(self->bones[self->partialBones[i]].node, &self->blendPoss[self->partialBones[i]]);
        }
    }
    for (i = 0; i < self->attachmentCount; i++) {
        Vec4_Default(&v);
        SoultreeObject_GetPositionIn(*(SoultreeObject **)((u8 *)self->attachments[i] + 8), NULL,
                                     &v);
        VEC4_SET(&d, k * v.x, k * v.y, k * v.z, 1.0f);
        o = &self->attachmentOffsets[i];
        o->x += d.x;
        o->y += d.y;
        o->z += d.z;
    }
}

/* ===================================== ContainerList<u8 *> copy (bone maps) */

static const char kListFile[] = "ContainerList.h";

int   ContainerList_BoneMap_Grow(ContainerList *self, s32 capacity);

/* 0x00140b30 (48 B) ContainerList::ContainerList */
ContainerList *ContainerList_BoneMap_ctor(ContainerList *self)
{
    self->items = NULL;
    self->count = 0;
    self->growBy = 0;
    self->capacity = 0;
    self->bits.allocated = 0;
    return self;
}

/* 0x00140b60 (124 B) allocates capacity slots */
int ContainerList_BoneMap_Init(ContainerList *self, s32 capacity, s32 growBy)
{
    self->items = (void **)Mem_Alloc(capacity * 4, kListFile, 65);
    self->growBy = growBy;
    self->capacity = capacity;
    self->bits.allocated = 1;
    return self->items != NULL ? 1 : 0;
}

/* 0x00140be0 (124 B) appends, growing by growBy */
int ContainerList_BoneMap_Add(ContainerList *self, u8 *item)
{
    if (!(self->count < self->capacity ||
        ContainerList_BoneMap_Grow(self, self->count + self->growBy))) {
        return 0;
    }
    self->items[self->count] = item;
        self->count++;
        return 1;
}

/* 0x00140c60 (92 B) item i replaced by the last */
int ContainerList_BoneMap_RemoveAt(ContainerList *self, s32 i)
{
    if (self->count <= 0 || self->items == NULL || !(i < self->count))
        return 0;
    self->items[i] = self->items[self->count - 1];
    self->count--;
    return 1;
}

/* 0x00140cc0 (20 B) */
u8 *ContainerList_BoneMap_Get(ContainerList *self, s32 i)
{
    return (u8 *)self->items[i];
}

/* 0x00140ce0 (152 B) reallocates to capacity slots */
int ContainerList_BoneMap_Grow(ContainerList *self, s32 capacity)
{
    void **items, **old;

    if (!(capacity > self->capacity)) {
        return 0;
    }
    items = (void **)Mem_Alloc(capacity << 2, kListFile, 77);
        if (items == NULL)
            return 0;
        memcpy(items, self->items, self->capacity << 2);
        old = self->items;
        self->items = items;
        Mem_FreeUntagged(old);
        self->capacity = capacity;
        return 1;
}

/* 0x00140d80 (16 B) the GameObject vtable's slot 0: the dtor through the
   virtual base's offset */
#ifdef __MWERKS__
/* compiler-made virtual-base thunk: this += *(this + 0x30) - 0x238 */
asm Character *Character_GameObjectDtor(GameObject *go, short flag)
{
    .set noreorder
    lw t9, 0x30(a0)
    addiu a0, a0, -568
    j Character_dtor
    addu a0, a0, t9
}
#else
Character *Character_GameObjectDtor(GameObject *go, short flag)
{
    return Character_dtor((Character *)((u8 *)go - 0x238 + *(s32 *)((u8 *)go + 0x30)), flag);
}
#endif

/* the vtables (the original's compiler-made tables, as data from tools/gen_vtables.py: typeinfo, offset
   to top, the slots) */
static const void *BaseObject_typeinfo[2] = { "BaseObject", 0 };          /* 0x0041ec80 */
static const void *GameObject_typeinfo_bases[] = {           /* 0x0041ec98 */
    (void *)BaseObject_typeinfo, 0, 0, 0,
};
static const void *GameObject_typeinfo[2] = { "GameObject", GameObject_typeinfo_bases };          /* 0x0041eca8 */
static const void *Character_typeinfo_bases[] = {            /* 0x0041ecb0 */
    (void *)BaseObject_typeinfo, (void *)568, (void *)GameObject_typeinfo, (void *)568, 0, 0,
};
static const void *Character_typeinfo[2] = { "Character", Character_typeinfo_bases };           /* 0x0041ecc8 */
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
void *Character_vtable[] = {                  /* 0x00452500 */
    (void *)Character_typeinfo, 0, (void *)Character_dtor,
};
void *Character_vtable_238[] = {              /* 0x0045250c */
    (void *)Character_typeinfo, (void *)-568, (void *)Character_GameObjectDtor, (void *)BaseObject_AddRef,
    (void *)GameObject_Release, (void *)BaseObject_RefCount, (void *)GameObject_Deactivate,
    (void *)GameObject_DeactivateTree, (void *)GameObject_Activate, (void *)GameObject_ActivateTree,
    (void *)GameObject_OnDeactivate, (void *)GameObject_OnActivate, (void *)GameObject_Self,
    (void *)GameObject_TickInactive, (void *)GameObject_Tick, (void *)GameObject_Slot13,
    (void *)GameObject_PrepareGeom, (void *)GameObject_RenderPre3D, (void *)GameObject_Render3D,
    (void *)GameObject_RenderPost3D, (void *)GameObject_Pause, (void *)GameObject_LostFocus,
    (void *)GameObject_Restore, (void *)GameObject_HandleEvent, (void *)GameObject_KeyUp,
    (void *)GameObject_KeyDown, (void *)GameObject_HandlePacket, (void *)GameObject_Kill,
    (void *)GameObject_DumpHierarchy,
};

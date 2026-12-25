// cc: 2.96 -O2 -G0
/* Medius DME library: description of the types of messages, objects and streams, and their callbacks.
   Names of functions and members are ours: the executable holds none for this file. */

#include "dme.h"

void *RtMalloc(u32 size); /* 0x00396b18 */

#define MAX_MESSAGE_FIELDS 32
#define MAX_OBJECT_FIELDS 64
#define FIRST_OBJECT_TYPE 16         /* a field with a lower type is a basic one, the others are objects themselves */

typedef struct {                /* a field of a message, for the byte order conversion */
    int offset;                 /* base of the message - address of the field */
    short size;
    short count;
} MessageField;

typedef struct {                /* what is known of one message type */
    int fieldCount;
    MessageField field[MAX_MESSAGE_FIELDS];
    void *handler;
} MsgInfo;

typedef struct {                /* when a field of an object is sent */
    u32 interval;
    int mode;                   /* 0 = not alone, 1 = when it changes, else when the difference is over the limit */
    double limit;
    u8 flags;
} FieldRules;

typedef struct {                /* a field of an object type */
    int offset;
    int size;
    int count;
    int type;
    FieldRules rules;
} ObjectField;

typedef struct {
    int size;
    int count;
    char name[32];
    ObjectField *fields[MAX_OBJECT_FIELDS];
    int offsets[MAX_OBJECT_FIELDS];
} ObjectType;

typedef void (*ObjectCallback)(u32 client, u32 object);
typedef void (*FieldCallback)(u32 client, u32 object, u32 field);
typedef int (*ObjectFilter)(int client, int index);
typedef void (*StreamCallback)(int client, int index, void *data, int length);
typedef void (*StreamClosedCallback)(int client, int index);

extern int g_dmeInitialized; /* 0x0041d2f0 */
extern int g_fieldCount; /* 0x0041d350 */
extern int g_curElementCount; /* 0x0041d354 */
MessageField g_fields[256 / sizeof(MessageField)]; /* 0x00511278 */
int g_curElement[64]; /* 0x00511378 */
extern MsgInfo *g_msgInfo[][256]; /* 0x00511a58 */
extern ObjectCallback g_onCreate[]; /* 0x00517258 */
extern FieldCallback g_onUpdate[]; /* 0x00517298 */
extern ObjectCallback g_onDelete[]; /* 0x005172d8 */
extern u8 g_numMsgTypes[]; /* 0x00518318 */
extern int g_elementCount; /* 0x0051910c */
extern int g_structCount; /* 0x00519110 */
extern int g_callbackCount; /* 0x00519114 */
extern int g_numStreamKinds; /* 0x00519118 */
extern ObjectType g_objectTypes[]; /* 0x00519138 */
extern ObjectFilter g_objectFilters[]; /* 0x0051b3b8 */
extern void *g_streamKinds[]; /* 0x0051b4b8 */
ObjectField g_element[40960 / sizeof(ObjectField)]; /* 0x0051b4f8 */
extern StreamCallback g_onStreamData[]; /* 0x005254f8 */
extern StreamClosedCallback g_onStreamClosed[]; /* 0x00525538 */

/* 0x003a5440 (40 B) starts the description of a message type */
int MsgTypeBegin(void)
{
    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    g_fieldCount = 0;
    return 0;
}

/* 0x003a5468 (120 B) one more field */
int MsgTypeAddField(void *base, void *field, int size, int count)
{
    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    if (base == 0) return DME_ERR_BAD_ARG;
    if (field == 0) return DME_ERR_BAD_ARG;
    if (size <= 0) return DME_ERR_BAD_ARG;
    if (count <= 0) return DME_ERR_BAD_ARG;
    g_fields[g_fieldCount].offset = (char *)base - (char *)field;
    g_fields[g_fieldCount].size = size;
    g_fields[g_fieldCount].count = count;
    g_fieldCount++;
    return 0;
}

/* 0x003a54e0 (40 B) starts the description of an object type */
int ObjectTypeBegin(void)
{
    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    g_curElementCount = 0;
    return 0;
}

static inline ObjectField *ObjectFieldAt(u32 index)
{
    if (index >= 1024) return 0;
    return &g_element[index];
}

/* 0x003a5508 (224 B) one more field */
int ObjectTypeAddField(int *index, int offset, int size, int type, int count, FieldRules *rules)
{
    ObjectField *e;

    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    if (index == 0) return DME_ERR_BAD_ARG;
    if (size <= 0) return DME_ERR_BAD_ARG;
    if (count <= 0) return DME_ERR_BAD_ARG;
    if (g_curElementCount >= MAX_OBJECT_FIELDS) return DME_ERR_NO_ROOM;
    if ((u32)g_elementCount >= 1024) return DME_ERR_NO_ROOM;
    e = ObjectFieldAt(g_elementCount);
    if (e == 0) return DME_ERR_NO_ENTRY;
    e->offset = offset;
    e->size = size;
    e->type = type;
    e->count = count;
    if (rules != 0) e->rules = *rules;
    g_curElement[g_curElementCount] = g_elementCount;
    *index = g_curElementCount;
    g_curElementCount++;
    g_elementCount++;
    return 0;
}

/* 0x003a55e8 (272 B) appends the fields of an object type, nested ones included, at an offset */
void ObjectTypeAppend(ObjectType *to, ObjectType *from, int offset)
{
    int i;
    ObjectField *e;

    if (to == 0) return;
    if (from == 0) return;
    for (i = 0; i < from->count; i++) {
        e = from->fields[i];
        if (e->type >= FIRST_OBJECT_TYPE) {
            ObjectTypeAppend(to, &g_objectTypes[e->type - FIRST_OBJECT_TYPE], offset + e->offset);
        } else {
            to->offsets[to->count] = offset + e->offset;
            to->fields[to->count] = e;
            to->count++;
        }
    }
}

/* 0x003a56f8 (448 B) ends the description of an object type and gives its number */
int ObjectTypeEnd(int *index, const char *name, int size)
{
    int i = 0;
    ObjectType *s;
    ObjectField *e;

    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    if (index == 0) return DME_ERR_BAD_ARG;
    if (name == 0) return DME_ERR_BAD_ARG;
    if (size <= 0) return DME_ERR_BAD_ARG;
    if ((u32)g_structCount >= 16) return DME_ERR_NO_ROOM;
    s = &g_objectTypes[g_structCount];
    if (s == 0) return DME_ERR_NO_ENTRY;
    s->size = size;
    s->count = 0;
    strncpy(s->name, name, sizeof(s->name));
    for (; i < g_curElementCount; i++) {
        e = &g_element[g_curElement[i]];
        if (e == 0) continue;
        if (e->type >= FIRST_OBJECT_TYPE) {
            ObjectTypeAppend(s, &g_objectTypes[e->type - FIRST_OBJECT_TYPE], e->offset);
        } else {
            s->offsets[s->count] = e->offset;
            s->fields[s->count] = e;
            s->count++;
        }
    }
    *index = g_structCount;
    g_structCount++;
    return 0;
}

/* 0x003a58b8 (128 B) a kind of stream: its two callbacks, and if the master passes it on */
int StreamKindAdd(int *index, void *onData, void *onClosed, void *kind)
{
    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    if ((u32)g_numStreamKinds >= 16) return DME_ERR_NO_MEMORY;
    if (index == 0) return DME_ERR_BAD_ARG;
    *index = -1;
    *index = g_numStreamKinds;
    g_onStreamData[*index] = onData;
    g_onStreamClosed[*index] = onClosed;
    g_streamKinds[*index] = kind;
    g_numStreamKinds++;
    return 0;
}

/* 0x003a5940 (88 B) a filter: which clients get an object */
int ObjectFilterAdd(int *index, void *filter)
{
    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    if (index == 0) return DME_ERR_BAD_ARG;
    *index = g_callbackCount;
    g_objectFilters[*index] = filter;
    g_callbackCount++;
    return 0;
}

/* 0x003a5998 (224 B) ends the description of a message type and gives its number in its class */
int MsgTypeEnd(int *type, int msgClass, void *handler)
{
    MsgInfo *t;

    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    if (type == 0) return DME_ERR_BAD_ARG;
    if ((u32)msgClass >= 6) return DME_ERR_BAD_ARG;
    *type = g_numMsgTypes[msgClass];
    t = RtMalloc(sizeof(MsgInfo));
    g_msgInfo[msgClass][*type] = t;
    t->fieldCount = g_fieldCount;
    memcpy(t->field, g_fields, g_fieldCount * sizeof(MessageField));
    t->handler = handler;
    g_numMsgTypes[msgClass]++;
    return 0;
}

/* 0x003a5a78 (32 B) the same for the messages of the application */
int AppMsgTypeEnd(int *type, void *handler)
{
    return MsgTypeEnd(type, 2, handler);
}

/* 0x003a5a98 (80 B) what to call when an object of a type is created, updated or deleted */
int SetObjectCallbacks(u32 type, void *onCreate, void *onUpdate, void *onDelete)
{
    if (g_dmeInitialized == 0) return DME_ERR_NOT_INITIALIZED;
    if (type >= 16) return DME_ERR_BAD_ARG;
    g_onCreate[type] = onCreate;
    g_onUpdate[type] = onUpdate;
    g_onDelete[type] = onDelete;
    return 0;
}

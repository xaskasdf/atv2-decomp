// cc: mwcc-3.0.3-loop8 -Cpp_exceptions on -RTTI on
/* The Metrowerks C++ runtime: throwing. The compiler gives each function a record: the shape of its frame, ranges of
   its code, and for each range a list of actions (objects to destroy, catch blocks). A throw walks up the stack.
   Written from the executable. The body of __unexpected was written from the disassembly by an author who had not opened
   the public project mwcc-decomp; the name of #pragma exception_magic is among the strings of the compiler. An earlier
   version of this file had its __unexpected written after a few lines of that project had been seen; it was replaced.
   Where the names of the structures come from: the provenance note for LICENSES.md. */
#include "exception.h"

typedef unsigned long u64;
typedef unsigned int u128 __attribute__((mode(TI)));

/* 0x0034d350 (80 B) std::exception::~exception */
extern "C" void __dt__Q23std9exceptionFv();
/* 0x0034d4a0 (16 B) std::exception::what */
extern "C" void what__Q23std9exceptionCFv();
/* 0x0034e260 (96 B) std::bad_exception::~bad_exception */
extern "C" void __dt__Q23std13bad_exceptionFv();
/* 0x0034f190 (16 B) std::bad_exception::what */
extern "C" void what__Q23std13bad_exceptionCFv();

extern int __vt__Q23std9exception[];          /* 0x00460ec0 */
extern int __vt__Q23std13bad_exception[];     /* 0x00460ee0 */
extern "C" void __dl__FPv(void *);            /* 0x00103e70 */

namespace std {

class bad_exception : public exception {
public:
    bad_exception() {}
    virtual ~bad_exception() {}
    virtual const char *what() const { return "bad_exception"; }
};

}

struct HandlerRecord {            /* in the frame of the function which catches */
    void *location;               /* the object thrown */
    const char *type;
    Dtor dtor;
    void *visiblePart;            /* the part of it which the handler sees */
    void *pointer;                /* a copy, when a pointer was thrown */
    char *action;                 /* of an exception specification */
};

struct FrameInfo {
    u32 size;                     /* of the frame */
    u32 saved;                    /* offset of the saved registers */
    int gprs;                     /* number of $16.. saved */
    int flag10;
    int framePointer;             /* $30 is the frame pointer */
    u32 fprs;                     /* number of $f20.. saved */
};

/* the registers which functions save, and the frame they are in */
struct SavedState {
    u128 gpr[32];
    FrameInfo frame;
    int fpr[32];
    int pad[2];
};

struct ThrowContext {
    const char *type;
    void *location;
    Dtor dtor;
    HandlerRecord *caught;            /* throw; */
    char *returnAddress;
    char *sp, *fp, *throwSp;
    SavedState saved;
};

struct ExceptionRange { char *start; u32 size; char *record; };  /* bit 0 of size: the record itself is in the 4 bytes */

struct ExceptionInfo {
    char *function;
    char *record;
    char *action;
    ExceptionRange *first, *end;
    struct { int unused; } table;
};

struct ActionIterator { ExceptionInfo info; ThrowContext context; };

/* what a step does; the numbers are the ones in the records */
enum {
    STEP_NONE,                    /* nothing left in this function */
    STEP_CONTINUE_AT,             /* the next step is somewhere else */
    STEP_FRAME_OBJECT,            /* these destroy: an object in the frame */
    STEP_FRAME_OBJECT_IF,         /*   the same, if a flag is set */
    STEP_POINTED_OBJECT,          /*   an object whose address is in the frame or in a register */
    STEP_FRAME_ROW,               /*   an array in the frame */
    STEP_PARENT_PART,             /*   the base class's part of an object */
    STEP_FIELD,                   /*   a member of an object */
    STEP_FIELD_IF,
    STEP_FIELD_ROW,
    STEP_FREE_MEMORY,             /* gives back the memory of a new whose constructor threw */
    STEP_FREE_MEMORY_IF,
    STEP_HANDLER,                 /* a catch block */
    STEP_RUNNING_HANDLER,         /* a catch block which had not ended */
    STEP_STOP_PROGRAM,
    STEP_ALLOWED_TYPES            /* an exception specification */
};
#define STEP_KIND           0x1f
#define STEP_ADDRESS_IN_REG 0x20  /* the pointer is in a register, not in the frame */
#define STEP_TEST_IN_REG    0x40  /* the condition also */
#define STEP_IS_LAST        0x80

/* the operands of the steps */
struct ContinueAtStep     { int offset; };
struct FrameObjectStep    { int local; };
struct FrameObjectIfStep  { int local, cond; };
struct PointedObjectStep  { int pointer; };
struct FrameRowStep       { u32 size, count; int local; };
struct FieldStep          { int offset, object; };
struct FieldIfStep        { int offset, object, cond; };
struct FieldRowStep       { u32 size, count; int offset, object; };
struct FreeMemoryIfStep   { int object, cond; };
struct HandlerStep        { const char *type; u32 pc; int info; };
struct RunningHandlerStep { int info; };
struct AllowedTypesStep   { u32 count, pc; int info; char *types; };

#define BYTE(p, i) ((u32)((u8 *)(p))[i])
#define WORD(p) (BYTE(p, 0) | BYTE(p, 1) << 8 | BYTE(p, 2) << 16 | BYTE(p, 3) << 24)

#define ReadPointer(p, out) (*(out) = (char *)WORD(p))

extern "C" char __throw_catch_compare(const char *thrownType, const char *catchType, long *offset); /* 0x0034d650 */
void terminate();                             /* 0x0034d8f0 */
void unexpected();                            /* 0x0034d8c0 */
extern ExceptionRange s_exceptionTable[];     /* 0x00460ef0 the linker leaves it empty: */
extern ExceptionRange s_exceptionTableEnd[];  /* 0x00460ef0 */

extern "C" int FindExceptionTable(ExceptionInfo *info, char *address);
char *__SkipUnwindInfo(char *p);
void FindExceptionRecord(char *address, ExceptionInfo *info);
void __SetupFrameInfo(ThrowContext *c, ExceptionInfo *info);
char *__PopStackFrame(ThrowContext *c, ExceptionInfo *info);
void __TransferControl(ThrowContext *c, ExceptionInfo *info, char *address);  /* throw_asm.cpp */
int NextAction(ActionIterator *it);
void UnwindStack(ThrowContext *c, ExceptionInfo *info, char *until);
char *FindExceptionHandler(ThrowContext *c, ExceptionInfo *info, long *offset);
HandlerRecord *FindMostRecentException(ThrowContext *c, ExceptionInfo *info);

/* 0x0034da50 (160 B) 1 to 4 bytes; the low bits of the first one give the length */
char *__DecodeUnsignedNumber(char *p, u32 *value)
{
    u32 b = (u8)p[0];
    if (!(b & 1)) {
        *value = b >> 1;
        return p + 1;
    } else {
        u32 b1 = (u8)p[1];
        if (!(b & 2)) {
            b >>= 2;
            *value = b << 8 | b1;
            return p + 2;
        } else {
            u32 b2 = (u8)p[2];
            if (!(b & 4)) {
                *value = b2 | ((b >> 3) << 16 | b1 << 8);
                return p + 3;
            } else {
                *value = (u8)p[3] | (b2 << 8 | ((b >> 3) << 24 | b1 << 16));
                return p + 4;
            }
        }
    }
}

/* 0x0034daf0 (160 B) */
char *__DecodeSignedNumber(char *p, int *value)
{
    int b = p[0];
    if (!(b & 1)) {
        *value = b >> 1;
        return p + 1;
    } else {
        u32 b1 = (u8)p[1];
        if (!(b & 2)) {
            b >>= 2;
            *value = b << 8 | b1;
            return p + 2;
        } else {
            u32 b2 = (u8)p[2];
            if (!(b & 4)) {
                *value = b2 | ((b >> 3) << 16 | b1 << 8);
                return p + 3;
            } else {
                *value = (u8)p[3] | (b2 << 8 | ((b >> 3) << 24 | b1 << 16));
                return p + 4;
            }
        }
    }
}

/* 0x0034db90 (64 B) the end of a catch block */
extern "C" void __end__catch(HandlerRecord *c)
{
    if (c->location && c->dtor) c->dtor(c->location, -1);
}

static inline char *DecodeCatch(char *p, HandlerStep *act)
{
    char *q = p + 5;
    act->type = (const char *)WORD(p + 1);
    act->type = act->type ? act->type : 0;
    q = __DecodeUnsignedNumber(q, &act->pc);
    return __DecodeSignedNumber(q, &act->info);
}

static inline char *At(char *base, long offset) { return base + offset; }

/* 0x0034dbd0 (400 B) */
void __ThrowHandler(ThrowContext *c)
{
    ExceptionInfo info;
    HandlerStep act;
    long offset, at;
    char *p;
    HandlerRecord *to;

    FindExceptionRecord(c->returnAddress, &info);
    if (!info.record) terminate();
    __SetupFrameInfo(c, &info);
    if (!c->type) c->caught = FindMostRecentException(c, &info);
    else c->caught = 0;

    p = FindExceptionHandler(c, &info, &offset);
    DecodeCatch(p, &act);
    UnwindStack(c, &info, p);

    at = offset;
    to = (HandlerRecord *)At(c->fp, act.info);
    to->location = c->location;
    to->type = c->type;
    to->dtor = c->dtor;
    if (*c->type == '*') {
        to->visiblePart = &to->pointer;
        u32 pointer = *(u32 *)c->location;
        pointer += at;
        to->pointer = (void *)pointer;
    } else {
        to->visiblePart = At((char *)c->location, at);
    }
    __TransferControl(c, &info, info.function + act.pc);
}

static inline u8 StepHere(ActionIterator *it)
{
    if (it->info.action) return *(u8 *)it->info.action & STEP_KIND;
    else return STEP_NONE;
}

static inline char MatchSpec(const char *type, AllowedTypesStep *spec)
{
    long offset;
    char *p = spec->types;
    for (u32 i = 0; i < spec->count; p += 4, i++) {
        char *volatile caught;
        ReadPointer(p, &caught);
        if (__throw_catch_compare(type, caught, &offset)) return 1;
    }
    return 0;
}

static inline char *DecodeSpec(char *p, AllowedTypesStep *spec)
{
    p = __DecodeUnsignedNumber(p + 1, &spec->count);
    p = __DecodeUnsignedNumber(p, &spec->pc);
    p = __DecodeSignedNumber(p, &spec->info);
    spec->types = p;
    return p;
}

/* 0x0034dd60 (816 B) the action of the first catch block up the stack which takes the object */
char *FindExceptionHandler(ThrowContext *c, ExceptionInfo *info, long *offset)
{
    ActionIterator it;
    u8 action;

    it.info = *info;
    it.context = *c;
    for (action = StepHere(&it);; action = NextAction(&it)) {
        switch (action) {
        case STEP_HANDLER: {
            HandlerStep act;
            char *p = it.info.action;
            DecodeCatch(p, &act);
            if (!__throw_catch_compare(c->type, act.type, offset)) break;
            goto found;                       /* out of the switch and the loop */
        }
        case STEP_ALLOWED_TYPES: {
            AllowedTypesStep spec;
            DecodeSpec(it.info.action, &spec);
            if (!MatchSpec(c->type, &spec)) {
                char *until = it.info.action;
                UnwindStack(c, info, until);
                HandlerRecord *to = (HandlerRecord *)(c->fp + spec.info);
                to->location = c->location;
                to->type = c->type;
                to->dtor = c->dtor;
                to->action = until;
                __TransferControl(c, info, info->function + spec.pc);
            }
            break;
        }
        case STEP_NONE: case STEP_FRAME_OBJECT: case STEP_FRAME_OBJECT_IF: case STEP_POINTED_OBJECT:
        case STEP_FRAME_ROW: case STEP_PARENT_PART: case STEP_FIELD: case STEP_FIELD_IF: case STEP_FIELD_ROW:
        case STEP_FREE_MEMORY: case STEP_FREE_MEMORY_IF: case STEP_RUNNING_HANDLER:
            break;
        default:
            terminate();
            goto found;                       /* terminate does not return */
        }
    }
found:
    return it.info.action;
}

/* 0x0034e090 (464 B) a function with an exception specification has let another exception out: caught->action is the
   specification's action. unexpected() may throw an exception which the specification allows, and that one goes on;
   any other becomes std::bad_exception if the specification allows that, and else the program ends. */
extern "C" void __unexpected(HandlerRecord *caught)
{
#pragma exception_magic               /* __exception_magic: the compiler's own HandlerRecord of the catch block */
    char *action = caught->action;
    AllowedTypesStep spec;
    try {
        unexpected();
    } catch (...) {
        DecodeSpec(action, &spec);
        if (MatchSpec(((HandlerRecord *)&__exception_magic)->type, &spec)) throw;
        if (MatchSpec("!std::bad_exception!!", &spec)) throw std::bad_exception();
    }
    terminate();
}

/* 0x0034e2c0 (384 B) throw; : the exception of the innermost active catch block */
HandlerRecord *FindMostRecentException(ThrowContext *c, ExceptionInfo *info)
{
    ActionIterator it;
    RunningHandlerStep act;
    HandlerRecord *caught;
    u8 action;

    it.info = *info;
    it.context = *c;
    for (action = StepHere(&it);; action = NextAction(&it)) {
        switch (action) {
        case STEP_NONE: case STEP_FRAME_OBJECT: case STEP_FRAME_OBJECT_IF: case STEP_POINTED_OBJECT:
        case STEP_FRAME_ROW: case STEP_PARENT_PART: case STEP_FIELD: case STEP_FIELD_IF: case STEP_FIELD_ROW:
        case STEP_FREE_MEMORY: case STEP_FREE_MEMORY_IF: case STEP_HANDLER: case STEP_ALLOWED_TYPES:
            continue;
        case STEP_RUNNING_HANDLER:
            break;
        default:
            terminate();
            break;
        }
        break;
    }
    __DecodeSignedNumber(it.info.action + 1, &act.info);
    caught = (HandlerRecord *)(it.context.fp + act.info);
    c->type = caught->type;
    c->location = caught->location;
    c->dtor = 0;
    c->caught = caught;
    return caught;
}

/* the next function up the stack */
static inline void PopFrame(ThrowContext *c, ExceptionInfo *info)
{
    FindExceptionRecord(__PopStackFrame(c, info), info);
    if (!info->record) terminate();
    __SetupFrameInfo(c, info);
}

static inline ThrowContext *Context(ActionIterator *it) { return &it->context; }
static inline u32 ArraySize(u32 n, u32 size) { return n * size; }
static inline int Flag(u8 flags, int flag) { return flags & flag; }
static inline Dtor ReadDtor(char *p) { return (Dtor)WORD(p); }
static inline char *AfterDtor(char *p) { return p + 4; }

#define COND(n)    (condInRegister ? (char)c->saved.gpr[n] : *(char *)(c->fp + n))
#define POINTER(n) (inRegister ? (char *)(int)c->saved.gpr[n] : *(char **)(c->fp + n))

/* 0x0034e440 (2160 B) carries out the actions up to the one at until */
void UnwindStack(ThrowContext *c, ExceptionInfo *info, char *until)
{
    u8 flags;
    for (;;) {
        if (info->action == 0) {
            PopFrame(c, info);
            if (info->action == 0) continue;
        }
        char *p = info->action;
        flags = *p;
        switch (flags & STEP_KIND) {
        case STEP_CONTINUE_AT: {
            int offset;
            __DecodeSignedNumber(p + 1, &offset);
            info->action += offset;
            break;
        }
        case STEP_FRAME_OBJECT: {
            int local;
            p = __DecodeSignedNumber(p + 1, &local);
            ((Dtor)WORD(p))(c->fp + local, -1);
            info->action = p + 4;
            break;
        }
        case STEP_FRAME_OBJECT_IF: {
            int local, cond;
            int condInRegister = Flag(flags, STEP_TEST_IN_REG);
            p = __DecodeSignedNumber(p + 1, &cond);
            p = __DecodeSignedNumber(p, &local);
            Dtor dtor = ReadDtor(p);
            char *next = AfterDtor(p);
            if (COND(cond)) dtor(c->fp + local, -1);
            info->action = next;
            break;
        }
        case STEP_POINTED_OBJECT: {
            int pointer;
            int inRegister = Flag(flags, STEP_ADDRESS_IN_REG);
            p = __DecodeSignedNumber(p + 1, &pointer);
            Dtor dtor = ReadDtor(p);
            char *next = AfterDtor(p);
            void *object = inRegister ? (void *)(int)c->saved.gpr[pointer] : *(void **)(c->fp + pointer);
            dtor(object, -1);
            info->action = next;
            break;
        }
        case STEP_FRAME_ROW: {
            u32 size, count;
            int local;
            p = __DecodeSignedNumber(p + 1, &local);
            p = __DecodeUnsignedNumber(p, &count);
            p = __DecodeUnsignedNumber(p, &size);
            Dtor dtor = ReadDtor(p);
            const char *next = p + 4;
            char *array = c->fp + local;
            u32 n;
            array += ArraySize(n = count, size);
            for (; n > 0; n--) {
                array -= size;
                dtor(array, -1);
            }
            info->action = (char *)next;
            break;
        }
        case STEP_PARENT_PART: {
            int offset, object;
            int inRegister = Flag(flags, STEP_ADDRESS_IN_REG);
            p = __DecodeSignedNumber(p + 1, &object);
            p = __DecodeSignedNumber(p, &offset);
            Dtor dtor = ReadDtor(p);
            char *next = AfterDtor(p);
            dtor(POINTER(object) + offset, 0);
            info->action = next;
            break;
        }
        case STEP_FIELD: {
            int offset, object;
            int inRegister = Flag(flags, STEP_ADDRESS_IN_REG);
            p = __DecodeSignedNumber(p + 1, &object);
            p = __DecodeSignedNumber(p, &offset);
            Dtor dtor = ReadDtor(p);
            char *next = AfterDtor(p);
            dtor(POINTER(object) + offset, -1);
            info->action = next;
            break;
        }
        case STEP_FIELD_IF: {
            int offset, object, cond;
            int condInRegister = Flag(flags, STEP_TEST_IN_REG);
            int inRegister = Flag(flags, STEP_ADDRESS_IN_REG);
            p = __DecodeSignedNumber(p + 1, &cond);
            p = __DecodeSignedNumber(p, &object);
            p = __DecodeSignedNumber(p, &offset);
            Dtor dtor = ReadDtor(p);
            char *next = AfterDtor(p);
            if (COND(cond)) dtor(POINTER(object) + offset, -1);
            info->action = next;
            break;
        }
        case STEP_FIELD_ROW: {
            u32 size, count;
            int offset, object;
            int inRegister = Flag(flags, STEP_ADDRESS_IN_REG);
            p = __DecodeSignedNumber(p + 1, &object);
            p = __DecodeSignedNumber(p, &offset);
            p = __DecodeUnsignedNumber(p, &count);
            p = __DecodeUnsignedNumber(p, &size);
            Dtor dtor = ReadDtor(p);
            const char *next = p + 4;
            char *array = inRegister ? (char *)(int)c->saved.gpr[object] + offset : *(char **)(c->fp + object) + offset;
            u32 n;
            array += ArraySize(n = count, size);
            for (; n > 0; n--) {
                array -= size;
                dtor(array, -1);
            }
            info->action = (char *)next;
            break;
        }
        case STEP_FREE_MEMORY: {
            int pointer;
            int inRegister = Flag(flags, STEP_ADDRESS_IN_REG);
            p = __DecodeSignedNumber(p + 1, &pointer);
            void (*del)(void *) = (void (*)(void *))WORD(p);
            char *next = AfterDtor(p);
            del(POINTER(pointer));
            info->action = next;
            break;
        }
        case STEP_FREE_MEMORY_IF: {
            int object, cond;
            int condInRegister = Flag(flags, STEP_TEST_IN_REG);
            int inRegister = Flag(flags, STEP_ADDRESS_IN_REG);
            p = __DecodeSignedNumber(p + 1, &cond);
            p = __DecodeSignedNumber(p, &object);
            void (*del)(void *) = (void (*)(void *))WORD(p);
            char *next = AfterDtor(p);
            if (COND(cond)) del(POINTER(object));
            info->action = next;
            break;
        }
        case STEP_HANDLER: {
            int caught;
            u32 pc;
            char *volatile type;
            if (until == p) return;
            ReadPointer(p + 1, &type);
            p = __DecodeUnsignedNumber(p + 5, &pc);
            info->action = __DecodeSignedNumber(p, &caught);
            break;
        }
        case STEP_RUNNING_HANDLER: {
            int caught;
            p = __DecodeSignedNumber(p + 1, &caught);
            HandlerRecord *active = (HandlerRecord *)(c->fp + caught);
            if (active->dtor) {
                if (c->location == active->location) c->dtor = active->dtor;    /* it is thrown again */
                else active->dtor(active->location, -1);
            }
            info->action = p;
            break;
        }
        case STEP_ALLOWED_TYPES: {
            int caught;
            u32 pc, count;
            if (until == p) return;
            p = __DecodeUnsignedNumber(p + 1, &count);
            p = __DecodeUnsignedNumber(p, &pc);
            p = __DecodeSignedNumber(p, &caught);
            info->action = p + count * 4;
            break;
        }
        default:
            terminate();
            break;
        }
        if (flags & STEP_IS_LAST) info->action = 0;
    }
}

/* 0x0034ecb0 (800 B) */
int NextAction(ActionIterator *it)
{
    ThrowContext *c = Context(it);
    for (;;) {
        char *p = it->info.action;
        if (p == 0 || (*(u8 *)p & STEP_IS_LAST)) {
            PopFrame(c, &it->info);
            if (it->info.action == 0) continue;
            break;
        }
        switch (*(u8 *)p & STEP_KIND) {
        case STEP_FRAME_OBJECT: {
            int local;
            p = __DecodeSignedNumber(p + 1, &local);
            it->info.action = p + 4;
            break;
        }
        case STEP_FRAME_OBJECT_IF: {
            int local, cond;
            p = __DecodeSignedNumber(p + 1, &cond);
            p = __DecodeSignedNumber(p, &local);
            it->info.action = p + 4;
            break;
        }
        case STEP_POINTED_OBJECT: {
            int pointer;
            p = __DecodeSignedNumber(p + 1, &pointer);
            it->info.action = p + 4;
            break;
        }
        case STEP_FRAME_ROW: {
            u32 size, count;
            int local;
            p = __DecodeSignedNumber(p + 1, &local);
            p = __DecodeUnsignedNumber(p, &count);
            p = __DecodeUnsignedNumber(p, &size);
            it->info.action = p + 4;
            break;
        }
        case STEP_PARENT_PART: {
            int offset, object;
            p = __DecodeSignedNumber(p + 1, &object);
            p = __DecodeSignedNumber(p, &offset);
            it->info.action = p + 4;
            break;
        }
        case STEP_FIELD: {
            int offset, object;
            p = __DecodeSignedNumber(p + 1, &object);
            p = __DecodeSignedNumber(p, &offset);
            it->info.action = p + 4;
            break;
        }
        case STEP_FIELD_IF: {
            int offset, object, cond;
            p = __DecodeSignedNumber(p + 1, &cond);
            p = __DecodeSignedNumber(p, &object);
            p = __DecodeSignedNumber(p, &offset);
            it->info.action = p + 4;
            break;
        }
        case STEP_FIELD_ROW: {
            u32 size, count;
            int offset, object;
            p = __DecodeSignedNumber(p + 1, &object);
            p = __DecodeSignedNumber(p, &offset);
            p = __DecodeUnsignedNumber(p, &count);
            p = __DecodeUnsignedNumber(p, &size);
            it->info.action = p + 4;
            break;
        }
        case STEP_FREE_MEMORY: {
            int pointer;
            p = __DecodeSignedNumber(p + 1, &pointer);
            it->info.action = p + 4;
            break;
        }
        case STEP_FREE_MEMORY_IF: {
            int object, cond;
            p = __DecodeSignedNumber(p + 1, &cond);
            p = __DecodeSignedNumber(p, &object);
            it->info.action = p + 4;
            break;
        }
        case STEP_HANDLER: {
            int caught;
            u32 pc;
            char *volatile type;
            ReadPointer(p + 1, &type);
            p = __DecodeUnsignedNumber(p + 5, &pc);
            it->info.action = __DecodeSignedNumber(p, &caught);
            break;
        }
        case STEP_RUNNING_HANDLER: {
            int caught;
            it->info.action = __DecodeSignedNumber(p + 1, &caught);
            break;
        }
        case STEP_ALLOWED_TYPES: {
            int caught;
            u32 pc, count;
            p = __DecodeUnsignedNumber(p + 1, &count);
            p = __DecodeUnsignedNumber(p, &pc);
            p = __DecodeSignedNumber(p, &caught);
            it->info.action = p + count * 4;
            break;
        }
        default:
            terminate();
            break;
        }
        break;
    }
    while ((*it->info.action & STEP_KIND) == STEP_CONTINUE_AT) {
        int offset;
        __DecodeSignedNumber(it->info.action + 1, &offset);
        it->info.action += offset;
    }
    return *it->info.action & STEP_KIND;
}

static inline ExceptionRange *SearchRange(char *address, ExceptionRange *table, int count)
{
    int lo = 0, mid, hi = count - 1;
    while (lo <= hi) {
        mid = (lo + hi) >> 1;
        ExceptionRange *r = &table[mid];
        if (address < r->start) hi = mid - 1;
        else if (address > r->start + (r->size & ~1)) lo = mid + 1;
        else return r;
    }
    return 0;
}

/* 0x0034efd0 (448 B) the record of the function at a return address, and the actions for that place */
void FindExceptionRecord(char *address, ExceptionInfo *info)
{
    info->record = 0;
    info->action = 0;
    if (!FindExceptionTable(info, address)) return;

    address = (char *)((long)(int)address & ~1);
    ExceptionRange *r = SearchRange(address, info->first, info->end - info->first);
    if (!r) return;
    if (r->size & 1) info->record = (char *)&r->record;
    else info->record = r->record;
    info->function = r->start;

    u32 at = address - r->start;
    char *p = __SkipUnwindInfo(info->record);
    u32 pc = 0;
    for (;;) {
        u32 gap, size, action;
        p = __DecodeUnsignedNumber(p, &gap);
        if (gap == 0) return;
        p = __DecodeUnsignedNumber(p, &size);
        p = __DecodeUnsignedNumber(p, &action);
        pc += gap;
        if (at < pc) return;
        pc += size;
        if (at <= pc) {
            info->action = info->record + action;
            return;
        }
    }
}

/* 0x0034f290 (80 B) */
char *__SkipUnwindInfo(char *p)
{
    u32 value;
    int fprs = *p & 0x40;
    p = __DecodeUnsignedNumber(p + 1, &value);
    p = __DecodeUnsignedNumber(p, &value);
    if (fprs) p = __DecodeUnsignedNumber(p, &value);
    return p;
}

/* 0x0034f2e0 (32 B) */
extern "C" int FindExceptionTable(ExceptionInfo *info, char *address)
{
    info->first = s_exceptionTable;
    info->end = s_exceptionTableEnd;
    return 1;
}

/* 0x0034f300 (176 B) */
void __SetupFrameInfo(ThrowContext *c, ExceptionInfo *info)
{
    char *p = info->record;
    int fprs = *p & 0x40;
    c->saved.frame.framePointer = *p & 0x20;
    c->saved.frame.flag10 = *p & 0x10;
    c->saved.frame.gprs = *p & 0xf;
    p = __DecodeUnsignedNumber(p + 1, &c->saved.frame.size);
    p = __DecodeUnsignedNumber(p, &c->saved.frame.saved);
    if (c->saved.frame.framePointer) c->fp = (char *)(int)c->saved.gpr[30];
    else c->fp = c->sp;
    if (fprs) __DecodeUnsignedNumber(p, &c->saved.frame.fprs);
    else c->saved.frame.fprs = 0;
}

/* 0x0034f3b0 (656 B) takes the registers which the function saved; the return address */
char *__PopStackFrame(ThrowContext *c, ExceptionInfo *info)
{
    char *address;
    u64 saved = c->saved.frame.saved;
    int hasFprs = *info->record & 0x40;
    u64 size = c->saved.frame.size;
    u64 gprs = c->saved.frame.gprs;
    u128 *p;
    int i;
    u64 fprs;
    int *fpr;

    if (hasFprs) {
        fprs = c->saved.frame.fprs;
        fpr = (int *)(c->fp + saved + (fprs * 4 + 15 & ~15));
        p = (u128 *)((u64)(u32)fpr + gprs * 16);
    } else {
        p = (u128 *)(c->fp + saved + gprs * 16);
    }
    if (c->saved.frame.framePointer) p++;
    address = *(char **)p;
    if (c->saved.frame.framePointer) {
        c->saved.gpr[30] = *--p;
    } else if (gprs == 9) {
        gprs--;
        c->saved.gpr[30] = *--p;
    }
    p -= gprs;
    for (i = 0; i < gprs; i++) c->saved.gpr[16 + i] = *p++;
    c->sp = c->fp + size;
    if (hasFprs) {
        fpr -= fprs;
        for (i = 0; i < fprs; i++) c->saved.fpr[20 + i] = *fpr++;
    }
    return address;
}

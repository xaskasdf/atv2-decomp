// cc: mwcc-3.0.3-loop8 -Cpp_exceptions on
/* The Metrowerks C++ runtime: arrays, new, type information, exceptions. */
#include "cpprt.h"

typedef void (*Handler)();

/* new[] of objects with a destructor keeps this before the first one */
struct ArrayHeader { u32 size, count, pad[2]; };

extern "C" void __dla__FPv(void *);           /* 0x00103f20 operator delete[] */
extern "C" void abort(void);

/* 0x0034cfc0 (160 B) delete[]: the size and the number of the elements are in the 16 bytes before them */
extern "C" void __destroy_new_array(void *array, Dtor dtor)
{
    if (array) {
        if (dtor) {
            u32 i;
            u32 n = ((ArrayHeader *)array)[-1].count;
            u32 size = ((ArrayHeader *)array)[-1].size;
            char *p = (char *)array + size * n;
            for (i = 0; i < n; i++) {
                p -= size;
                dtor(p, -1);
            }
        }
        __dla__FPv((ArrayHeader *)array - 1);
    }
}

/* 0x0034d060 (112 B) the last element first */
extern "C" void __destroy_arr(void *array, Dtor dtor, u32 size, u32 n)
{
    char *p = (char *)array + size * n;
    for (; n > 0; n--) {
        p -= size;
        dtor(p, -1);
    }
}

/* destroys the elements made so far when a constructor throws */
class PartialArray {
    char *array;
    u32 size, count;
    Dtor dtor;
public:
    u32 done;
    PartialArray(void *a, u32 s, u32 n, Dtor d) { array = (char *)a; size = s; count = n; dtor = d; done = count; }
    ~PartialArray()
    {
        if (done < count && dtor) {
            char *p = array + size * done;
            while (done > 0) {
                p -= size;
                dtor(p, -1);
                done--;
            }
        }
    }
};

/* 0x0034d0d0 (304 B) */
extern "C" void __construct_array(void *array, Ctor ctor, Dtor dtor, u32 size, u32 n)
{
    PartialArray made(array, size, n, dtor);
    char *p = (char *)array;
    for (made.done = 0; made.done < n; made.done++, p += size) ctor(p, 1);
}

/* 0x0034d200 (336 B) */
extern "C" void *__construct_new_array(void *block, Ctor ctor, Dtor dtor, u32 size, u32 n)
{
    char *array;
    if ((array = (char *)block) != 0) {
        ((ArrayHeader *)array)->size = size;
        ((ArrayHeader *)array)->count = n;
        array += sizeof(ArrayHeader);
        if (ctor) {
            PartialArray made(array, size, n, dtor);
            char *p = array;
            for (made.done = 0; made.done < n; made.done++, p += size) ctor(p, 1);
        }
    }
    return array;
}

/* 0x0034d650 (624 B) does a handler for catchType take an object of thrownType? offset: of the base class in it */
extern "C" char __throw_catch_compare(const char *thrownType, const char *catchType, long *offset)
{
    const char *c;
    *offset = 0;
    if ((c = catchType) == 0) return 1;           /* catch (...) */

    if (*c == 'P') {                              /* catch (void *) */
        c++;
        if (*c == 'C') c++;
        if (*c == 'V') c++;
        if (*c == 'v') {
            if (*thrownType == 'P' || *thrownType == '*') return 1;
        }
        c = catchType;
    }
    switch (*thrownType) {
    case '*':                                     /* a class, or a pointer to it: "!class!offset!class!offset!!" */
    case '!':
        if (*thrownType++ != *c++) return 0;
        for (;;) {
            if (*thrownType == *c++) {
                if (*thrownType++ == '!') {
                    long value;
                    for (value = 0; *thrownType != '!';) value = value * 10 + *thrownType++ - '0';
                    *offset = value;
                    return 1;
                }
            } else {
                while (*thrownType++ != '!') ;
                while (*thrownType++ != '!') ;
                if (*thrownType == 0) return 0;
                c = catchType + 1;
            }
        }
        return 0;
    }
    while ((*thrownType == 'P' || *thrownType == 'R') && *thrownType == *c) {
        thrownType++;
        c++;
        if (*c == 'C') {
            if (*thrownType == 'C') thrownType++;
            c++;
        }
        if (*thrownType == 'C') return 0;
        if (*c == 'V') {
            if (*thrownType == 'V') thrownType++;
            c++;
        }
        if (*thrownType == 'V') return 0;
    }
    for (; *thrownType == *c; thrownType++, c++) {
        if (*thrownType == 0) return 1;
    }
    return 0;
}

void defaultUnexpected();
void defaultTerminate();

Handler s_terminateHandler = defaultTerminate; /* 0x004107b0 */
Handler s_unexpectedHandler = defaultUnexpected; /* 0x004107b8 */

/* 0x0034d8c0 (48 B) */
void unexpected() { s_unexpectedHandler(); }

/* 0x0034d8f0 (48 B) */
void terminate() { s_terminateHandler(); }

/* 0x0034d920 (48 B) */
void defaultUnexpected() { s_terminateHandler(); }

/* 0x0034d950 (32 B) */
void defaultTerminate() { abort(); }

struct GlobalObject { GlobalObject *next; Dtor dtor; void *object; };
GlobalObject *s_globalObjects;         /* 0x004fd7b8 */

/* 0x0034d970 (80 B) */
extern "C" void __destroy_global_chain(void)
{
    GlobalObject *o;
    while ((o = s_globalObjects) != 0) {
        s_globalObjects = o->next;
        o->dtor(o->object, -1);
    }
}

/* 0x0034d9c0 (48 B) */
extern "C" void *__register_global_object(void *object, Dtor dtor, GlobalObject *link)
{
    link->next = s_globalObjects;
    link->dtor = dtor;
    link->object = object;
    s_globalObjects = link;
    return object;
}

/* 0x0034d9f0 (96 B) the static constructors */
extern "C" void __initialize_cpp_rts(Handler *first, Handler *end)
{
    for (Handler *p = first; p < end; p++) (*p)();
}

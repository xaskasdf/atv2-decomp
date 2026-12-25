// cc: mwcc-3.0.3-loop8 -Cpp_exceptions on -RTTI on -sdatathreshold=0
/* The Metrowerks C++ runtime: typeid */
#include "exception.h"

/* the names of the linker for what the compiler makes itself */
/* 0x0034d350 (80 B) std::exception::~exception */
extern "C" void __dt__Q23std9exceptionFv();
/* 0x0034d430 (96 B) std::bad_typeid::~bad_typeid */
extern "C" void __dt__Q23std10bad_typeidFv();
/* 0x0034d490 (16 B) std::bad_typeid::what */
extern "C" void what__Q23std10bad_typeidCFv();
/* 0x0034d4a0 (16 B) std::exception::what */
extern "C" void what__Q23std9exceptionCFv();
extern int __vt__Q23std9exception[];          /* 0x00460ec0 */
extern int __vt__Q23std10bad_typeid[];        /* 0x00460eb0 */
extern "C" void __dl__FPv(void *);            /* 0x00103e70 */

namespace std {

class bad_typeid : public exception {
public:
    bad_typeid() {}
    virtual ~bad_typeid() {}
    virtual const char *what() const { return "bad_typeid"; }
};

}

struct TypeInfo { const char *name; void *bases; };

TypeInfo s_unknownType = { "???", 0 };        /* 0x00410798 */

/* 0x0034d3a0 (144 B) typeid of an object: its class's virtual table begins with the type */
extern "C" TypeInfo *__get_typeid(void *object, long tableOffset)
{
    if (!object) throw std::bad_typeid();
    object = **(void ***)((char *)object + tableOffset);
    if (!object) return &s_unknownType;
    return (TypeInfo *)object;
}

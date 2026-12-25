// cc: mwcc-3.0.3-loop8 -Cpp_exceptions on -RTTI on -sdatathreshold=0
/* The Metrowerks C++ runtime: operator new */
#include "bad_alloc.h"

extern std::new_handler s_newHandler;         /* 0x004107a0 */
char s_newThrows = 1;                         /* 0x004107a8 */

/* the names of the linker for what the compiler makes itself */
extern "C" void __dt__Q23std9bad_allocFv();   /* 0x0034d530 */
extern int __vt__Q23std9bad_alloc[];          /* 0x00460ed0 */

/* 0x0034d5a0 (176 B) operator new */
extern "C" void *__nw__FUi(u32);

void *operator new(u32 size)
{
    void *block;
    if (size == 0) size = 1;
    while ((block = malloc((int)size)) == 0) {
        if (s_newHandler) s_newHandler();
        else if (s_newThrows) throw std::bad_alloc();
        else return 0;
    }
    return block;
}

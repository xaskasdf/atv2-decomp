// cc: mwcc-3.0.3-loop8 -Cpp_exceptions on -RTTI on -sdatathreshold=0
/* The Metrowerks C++ runtime: what operator new does without memory */
#include "bad_alloc.h"

/* the names of the linker for what the compiler makes itself */
/* 0x0034d530 (96 B) std::bad_alloc::~bad_alloc */
extern "C" void __dt__Q23std9bad_allocFv();
/* 0x0034d590 (16 B) std::bad_alloc::what */
extern "C" void what__Q23std9bad_allocCFv();
extern int __vt__Q23std9bad_alloc[];          /* 0x00460ed0 */
extern int __vt__Q23std9exception[];          /* 0x00460ec0 */
extern "C" void __dl__FPv(void *);            /* 0x00103e70 */

std::new_handler s_newHandler = std::default_new_handler; /* 0x004107a0 */

/* 0x0034d4b0 (128 B) std::default_new_handler. The only function of the runtime
   which no public build makes exact: the endless loop which the compiler itself puts after the call of __unexpected is
   filled up to 8 instructions, as all short loops here. 3.0.1-020123 does not fill this one, 3.0.3-020716 fills up to 7.
   Exact with the derived compiler mwcc-3.0.3-loop8: see tools/make_mwcc_loop8.py. */
extern "C" void default_new_handler__3stdFv();

void std::default_new_handler() throw(std::bad_alloc)
{
    throw std::bad_alloc();
}

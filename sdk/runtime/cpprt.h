/* The Metrowerks C++ runtime: what its files share. */
#ifndef SDK_RUNTIME_CPPRT_H
#define SDK_RUNTIME_CPPRT_H

typedef unsigned char u8;
typedef unsigned int u32;
typedef void *(*Ctor)(void *, int);
typedef void *(*Dtor)(void *, int);

struct HandlerRecord;

extern "C" void *malloc(u32);
extern "C" char __throw_catch_compare(const char *thrownType, const char *catchType, long *offset);
extern "C" void __throw(const char *type, void *location, Dtor dtor);
extern "C" void __unexpected(HandlerRecord *caught);

#endif

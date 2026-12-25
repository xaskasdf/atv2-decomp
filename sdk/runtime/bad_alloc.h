/* The Metrowerks C++ runtime: std::bad_alloc. */
#ifndef SDK_RUNTIME_BAD_ALLOC_H
#define SDK_RUNTIME_BAD_ALLOC_H
#include "exception.h"

namespace std {

class bad_alloc : public exception {
public:
    bad_alloc() {}
    virtual ~bad_alloc() {}
    virtual const char *what() const { return "bad_alloc"; }
};

typedef void (*new_handler)();
void default_new_handler() throw(bad_alloc);

}

#endif

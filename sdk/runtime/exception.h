/* The Metrowerks C++ runtime: std::exception. Each file of the runtime which uses it had the type's data once more. */
#ifndef SDK_RUNTIME_EXCEPTION_H
#define SDK_RUNTIME_EXCEPTION_H
#include "cpprt.h"

namespace std {

class exception {
public:
    exception() {}
    virtual ~exception() {}
    virtual const char *what() const { return "exception"; }
};

}

#endif

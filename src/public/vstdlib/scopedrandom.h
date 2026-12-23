#pragma once
#include "vstdlib/random.h"

// Override the uniform stream only for the current thread. Return the
// preceding override so nested effect callbacks restore their caller.
VSTDLIB_INTERFACE IUniformRandomStream *SwapThreadRandomStream(IUniformRandomStream *stream);

class CScopedRandomStream {
    CUniformRandomStream stream;
    IUniformRandomStream *previous;
public:
    explicit CScopedRandomStream(int seed) {
        stream.SetSeed(seed);
        previous=SwapThreadRandomStream(&stream);
    }
    ~CScopedRandomStream() { SwapThreadRandomStream(previous); }
    CScopedRandomStream(const CScopedRandomStream &)=delete;
    CScopedRandomStream &operator=(const CScopedRandomStream &)=delete;
};

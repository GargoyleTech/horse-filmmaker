// VGUI transfers KeyValues between modules. Use tier0 ownership even when
// allocation originates in the statically linked CRT or C++ operator new.
#include "../../core/vstdlib/heap.cpp"
#include <errno.h>

extern "C" {
// The same marker as public/tier0/memoverride.cpp. VGui_InitInterfacesList
// requires this from the module that provides the allocator overrides.
int __cdecl _heapmin() { return 1; }
size_t __cdecl _msize(void *p)
{
    if (!p) { errno=EINVAL; return size_t(-1); }
    return g_pMemAlloc->GetSize(p);
}
void *__cdecl _expand(void *p,size_t bytes)
{
    if (!p) { errno=EINVAL; return nullptr; }
    if (bytes<=_msize(p)) return p;
    errno=ENOMEM;
    return nullptr;
}
void *__cdecl _recalloc(void *p,size_t count,size_t bytes)
{
    if (bytes && count>size_t(-1)/bytes) { errno=ENOMEM; return nullptr; }
    size_t next=count*bytes;
    size_t old=p ? _msize(p) : 0;
    void *q=realloc(p,next);
    if (q && next>old) memset(static_cast<unsigned char*>(q)+old,0,next-old);
    return q;
}

// UCRT internal allocation helpers can return storage later released by
// ordinary free(), for instance when duplicating a string.
void *__cdecl _malloc_base(size_t bytes) {return malloc(bytes);}
void __cdecl _free_base(void *p) {free(p);}
void *__cdecl _calloc_base(size_t count,size_t bytes) {return calloc(count,bytes);}
void *__cdecl _realloc_base(void *p,size_t bytes) {return realloc(p,bytes);}
size_t __cdecl _msize_base(void *p) noexcept {return _msize(p);}
void *__cdecl _recalloc_base(void *p,size_t count,size_t bytes) {return _recalloc(p,count,bytes);}
void *__cdecl _expand_base(void *p,size_t bytes) {return _expand(p,bytes);}
}


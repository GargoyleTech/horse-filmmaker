// Release /MT consumers use both explicit g_pMemAlloc and ordinary allocation
// calls in the same containers. Keep that ownership within a single heap.
#include <stddef.h>
#include <string.h>
#include "tier0/memalloc.h"
#include "tier0/memdbgoff.h"

extern "C" {
void* __cdecl malloc(size_t bytes) { return g_pMemAlloc->Alloc(bytes ? bytes : 1); }
void __cdecl free(void* p) { if (p) g_pMemAlloc->Free(p); }
void* __cdecl realloc(void* p, size_t bytes)
{
    if (!p) return malloc(bytes);
    if (!bytes) { free(p); return nullptr; }
    return g_pMemAlloc->Realloc(p, bytes);
}
void* __cdecl calloc(size_t count, size_t size)
{
    if (size && count > size_t(-1) / size) return nullptr;
    void *p = malloc(count * size);
    if (p) memset(p, 0, count * size);
    return p;
}
}

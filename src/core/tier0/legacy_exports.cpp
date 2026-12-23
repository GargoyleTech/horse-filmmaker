#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cerrno>
#include <ctime>

#include "tier0/memalloc.h"




typedef void* (__cdecl *QtAllocate)(size_t);
typedef void (__cdecl *QtFree)(void*);
typedef void* (__cdecl *QtReallocate)(void*, size_t);

static void* AllocateQt(size_t size) { return g_pMemAlloc->Alloc(size); }
static void FreeQt(void* memory) { g_pMemAlloc->Free(memory); }
static void* ReallocateQt(void* memory, size_t size) { return g_pMemAlloc->Realloc(memory, size); }

extern "C" __declspec(dllexport) void Qt_GetCustomAllocators(
    QtAllocate* allocate, QtFree* release, QtReallocate* reallocate)
{
    *allocate = AllocateQt;
    *release = FreeQt;
    *reallocate = ReallocateQt;
}

extern "C" __declspec(dllexport) char* Plat_ctime(const __time64_t* time, char* buffer, size_t size)
{
    return _ctime64_s(buffer, size, time) == EINVAL ? NULL : buffer;
}

extern "C" __declspec(dllexport) struct tm* Plat_localtime(const __time64_t* time, struct tm* result)
{
    return _localtime64_s(result, time) == EINVAL ? NULL : result;
}

extern "C" __declspec(dllexport) bool Is64BitOS()
{
    return true;
}

extern "C" __declspec(dllexport) void EnableCrashingOnCrashes()
{
    typedef BOOL (WINAPI *GetPolicy)(LPDWORD);
    typedef BOOL (WINAPI *SetPolicy)(DWORD);
    HMODULE kernel = LoadLibraryA("kernel32.dll");
    GetPolicy get = reinterpret_cast<GetPolicy>(GetProcAddress(kernel, "GetProcessUserModeExceptionPolicy"));
    SetPolicy set = reinterpret_cast<SetPolicy>(GetProcAddress(kernel, "SetProcessUserModeExceptionPolicy"));
    DWORD flags;
    if (get && set && get(&flags))
        set(flags & ~1UL);
}

// SDK 2013 donor entry points shared by the Win32 and Win64 builds.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <intrin.h>
#define BUILD_DONOR_DATA
#include "donor_data.h"

#define DONOR_API extern "C" __declspec(dllexport)
struct MemoryInformation
{
    int version;
    unsigned totalPhysical, availablePhysical;
    unsigned totalVirtual, availableVirtual;
};
static_assert(sizeof(MemoryInformation)==20, "version 0 memory descriptor");

DONOR_API bool GetMemoryInformation(MemoryInformation *info)
{
    if (!info || info->version != 0)
        return false;
    MEMORYSTATUSEX s = {};
    s.dwLength = sizeof(s);
    if (!GlobalMemoryStatusEx(&s))
        return false;
    info->totalPhysical = unsigned(s.ullTotalPhys >> 20);
    info->availablePhysical = unsigned(s.ullAvailPhys >> 20);
    info->totalVirtual = unsigned(s.ullTotalVirtual >> 20);
    info->availableVirtual = unsigned(s.ullAvailVirtual >> 20);
    return true;
}

// Source's non-recording VCR wait path. Keep native WAIT_* results.
DONOR_API int ThreadWaitForObjects(int count, const HANDLE *handles, bool all, unsigned timeout)
{
    return int(g_pVCR->Hook_WaitForMultipleObjects(count, const_cast<const void **>(handles), all, timeout));
}

#if defined(_M_X64)
// Both donors use a writable comparand. cmpxchg16b requires an aligned
// destination and returns the observed pair to the caller on failure.
struct AtomicPair { __int64 low, high; };
DONOR_API bool ThreadInterlockedAssignIf128(volatile AtomicPair *dest,
                                           const AtomicPair *value, AtomicPair *expected)
{
    return _InterlockedCompareExchange128(&dest->low, value->high, value->low,
                                          &expected->low) != 0;
}
#endif

// HL2 release builds hush assert dialogs but still dispatch registered callbacks.
typedef void (__cdecl *AssertNotify)(const char *, int, const char *);
static void *volatile notify = NULL;
DONOR_API void SetAssertFailedNotifyFunc(AssertNotify fn)
{
    InterlockedExchangePointer(&notify, reinterpret_cast<void *>(fn));
}
DONOR_API void CallAssertFailedNotifyFunc(const char *file, int line, const char *message)
{
    AssertNotify fn = reinterpret_cast<AssertNotify>(
        InterlockedCompareExchangePointer(&notify, NULL, NULL));
    if (fn)
        fn(file, line, message);
}
DONOR_API bool HushAsserts() { return true; }

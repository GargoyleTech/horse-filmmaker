#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <stddef.h>

// SDK 2013 x64 inline TryLock and Unlock operate on an 8-byte owner.
// The SFM mutex keeps its separate 32-bit owner and depth at offset 4.
struct DonorMutex {
    volatile LONG64 owner;
    int depth;
};
static_assert(offsetof(DonorMutex, depth)==8, "SDK 2013 mutex layout");
#pragma comment(linker, "/export:?Lock@CThreadFastMutex@@AECAX_KI@Z=DonorMutexLock")
extern "C" void DonorMutexLock(volatile DonorMutex *mutex, LONG64 id, unsigned delay)
{
    unsigned spins = 0;
    while (mutex->owner != id && InterlockedCompareExchange64(&mutex->owner, id, 0) != 0)
    {
        if (delay == INFINITE || spins++ < 1024)
            YieldProcessor();
        else
            Sleep(delay);
    }
    ++mutex->depth;
}

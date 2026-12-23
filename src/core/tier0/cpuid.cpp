#include <intrin.h>
#include <cstring>

// cputopology.cpp supplies four consecutive DWORDs in EAX, EBX, ECX, EDX order.
extern "C" void Cpuid64(void *args)
{
    int regs[4];
    memcpy(regs, args, sizeof regs);
    __cpuidex(regs, regs[0], regs[2]);
    memcpy(args, regs, sizeof regs);
}
extern "C" __declspec(dllexport) __int64 ThreadInterlockedExchangeAdd64(
    volatile __int64 *p, __int64 delta)
{
    return _InterlockedExchangeAdd64(p, delta);
}

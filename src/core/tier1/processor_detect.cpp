#include <intrin.h>
static unsigned cpuFlags(int leaf) { int regs[4]; __cpuid(regs,leaf); return regs[3]; }
bool CheckMMXTechnology() { return cpuFlags(1)&(1u<<23); }
bool CheckSSETechnology() { return cpuFlags(1)&(1u<<25); }
bool CheckSSE2Technology() { return cpuFlags(1)&(1u<<26); }
bool Check3DNowTechnology() { int regs[4]; __cpuid(regs,0x80000000); return (unsigned)regs[0]>=0x80000001u && (cpuFlags(0x80000001)&(1u<<31)); }

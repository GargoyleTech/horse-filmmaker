#include "tier0/memalloc.h"
#include "tier1/utlmemory.h"
#include "particles/particles.h"
#include "blobulator/common/particle.h"
#include <algorithm>

// Take the address so the compiler emits the SDK's inline reallocator.
void *(*g_particleReallocateAligned)( void *, size_t, size_t ) = MemAlloc_ReallocAligned;

template CUtlMemoryAligned<ImpParticle, 16>::~CUtlMemoryAligned();
template void std::_Sort_heap( ParticleRenderData_t *, ParticleRenderData_t *,
                               bool (*)( const ParticleRenderData_t &, const ParticleRenderData_t & ) );

#include "tier1/mempool.h"
#include "sfmobjects/sfmanimationsetutils.h"

static_assert(sizeof(Context_t) == 0xe4, "The pool allocates 32-bit animation contexts");
DEFINE_FIXEDSIZE_ALLOCATOR(Context_t, 128, CUtlMemoryPool::GROW_SLOW);

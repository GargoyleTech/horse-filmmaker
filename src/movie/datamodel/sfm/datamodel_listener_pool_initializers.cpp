#include "datamodel/dmelement.h"

static_assert(sizeof(DmElementChangedListenerInfo_t) == 12, "Element listener node ABI");
static_assert(sizeof(DmAttributeChangedListenerInfo_t) == 12, "Attribute listener node ABI");
static_assert(sizeof(DmAttributeAddedListenerInfo_t) == 8, "Added listener node ABI");
static_assert(sizeof(DmAttributeRemovedListenerInfo_t) == 8, "Removed listener node ABI");
static_assert(sizeof(DmElementDeletedListenerInfo_t) == 8, "Deleted listener node ABI");

DEFINE_FIXEDSIZE_ALLOCATOR(DmElementChangedListenerInfo_t, 1024, CUtlMemoryPool::GROW_SLOW);
DEFINE_FIXEDSIZE_ALLOCATOR(DmAttributeChangedListenerInfo_t, 1024, CUtlMemoryPool::GROW_SLOW);

// The simple listener typedefs in the recovered header have no allocator member.
// Give each node type its own typed pool and keep its stock allocation label.
#define DEFINE_LISTENER_POOL(Node)                                    \
    static CUtlMemoryPool g_##Node##_Pool(sizeof(Node), 1024,         \
                                         CUtlMemoryPool::GROW_SLOW,   \
                                         #Node " pool")

DEFINE_LISTENER_POOL(DmAttributeAddedListenerInfo_t);
DEFINE_LISTENER_POOL(DmAttributeRemovedListenerInfo_t);
DEFINE_LISTENER_POOL(DmElementDeletedListenerInfo_t);

#undef DEFINE_LISTENER_POOL

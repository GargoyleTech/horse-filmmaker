#include "datamodel/dmelement.h"
#include "datamodel/dmattribute.h"

static_assert(sizeof(DmAttributeList_t) == 8, "attribute list node ABI");
static_assert(sizeof(CDmAttribute) == 24, "attribute ABI");
DEFINE_FIXEDSIZE_ALLOCATOR(DmAttributeList_t, 1024, CUtlMemoryPool::GROW_SLOW);
CUtlMemoryPool g_DataAlloc4(4, 1024, CUtlMemoryPool::GROW_SLOW, "4-byte data pool");
CUtlMemoryPool g_DataAlloc8(8, 1024, CUtlMemoryPool::GROW_SLOW, "8-byte data pool");
CUtlMemoryPool g_AttrAlloc(sizeof(CDmAttribute), 4096, CUtlMemoryPool::GROW_SLOW, "CDmAttribute pool");

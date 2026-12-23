#include "tier1/mempool.h"
#include "sfmobjects/dmegrapheditorstate.h"
#include "sfmobjects/dmeprojectedlight.h"
#include "sfmobjects/sfmanimationsetutils.h"
#include "sfmobjects/dmegrapheditorcurve.h"

static_assert(sizeof(LogPreview_t) == 0x20, "Log preview ABI");

CUtlMemoryPool CDmeGraphEditorState::s_Allocator(0xf0, 1024, CUtlMemoryPool::GROW_SLOW, "CDmeGraphEditorState pool");
CUtlMemoryPool CDmeProjectedLight::s_Allocator(0x1e8, 1024, CUtlMemoryPool::GROW_SLOW, "CDmeProjectedLight pool");
DEFINE_FIXEDSIZE_ALLOCATOR(LogPreview_t, 256, CUtlMemoryPool::GROW_SLOW);
CUtlMemoryPool CDmeGraphEditorCurve::s_Allocator(0x584, 1024, CUtlMemoryPool::GROW_SLOW, "CDmeGraphEditorCurve pool");

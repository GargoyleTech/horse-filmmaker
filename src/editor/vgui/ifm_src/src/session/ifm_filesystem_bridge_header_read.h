#pragma once
#include "filesystem.h"

// Isolated experiment: exact untyped DataModel DMX header-read contract only.
// `stockBase` and `buffer` remain caller-owned. Never pass the buffer to stock.
bool IfmReadDmxHeader(void* stockBase, const char* name, const char* pathId,
                      CUtlBuffer& buffer, int maxBytes, int startByte,
                      FSAllocFunc_t allocator);

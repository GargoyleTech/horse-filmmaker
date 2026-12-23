#pragma once

#include <cstddef>

#if !defined(_WIN32) || !defined(_M_IX86) || !defined(_MSC_VER)
#error This measured IFM model-info call requires MSVC-compatible Win32 x86.
#endif

namespace ifm_assets {

// Dispatch an already-collected, ordered sequence of model names. model_info
// must be a live VModelInfoClient004 receiver with the stock x86 vtable layout;
// names must address count readable pointers (or count must be zero). Each
// non-null name must remain valid for the synchronous virtual call. This does
// not collect, normalize, deduplicate, or own names, and ignores call results.
inline void PreloadCollectedModelNames(void* model_info,
                                       const char* const* names,
                                       std::size_t count) {
    using FindOrLoadModel = const void* (__thiscall *)(void*, const char*);
    for (std::size_t i = 0; i < count; ++i) {
        const char* name = names[i];
        if (!name || !*name || *name == '*') {
            continue;
        }
        auto** vtable = *reinterpret_cast<void***>(model_info);
        auto find_or_load = reinterpret_cast<FindOrLoadModel>(vtable[40]);
        (void)find_or_load(model_info, name);
    }
}

}  // namespace ifm_assets

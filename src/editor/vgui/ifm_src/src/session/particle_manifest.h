#pragma once

#include "tier1/KeyValues.h"

namespace ifm {

// Call at tool Init with the live interface acquired during ClientInit.
// The particle callbacks borrow each filename only for the duration of Load.
template<class Load, class Finish>
void QueryParticleManifest(void* clientTools, Load load, Finish finish) {
    static_assert(sizeof(void*) == 4, "VCLIENTTOOLS001 stock ABI is x86");
    using Post = void (__thiscall*)(void*, KeyValues*);
    auto table = *static_cast<void***>(clientTools);
    auto post = reinterpret_cast<Post>(table[0xdc / sizeof(void*)]);

    KeyValues::AutoDelete message(new KeyValues("QueryParticleManifest"));
    KeyValues* root = message;
    post(clientTools, root);
    for (auto* child = root->GetFirstTrueSubKey(); child; child = child->GetNextTrueSubKey()) {
        load(child->GetString("file", ""), true, false);
    }
    finish();
}

} // namespace ifm

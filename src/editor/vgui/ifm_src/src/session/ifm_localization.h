#pragma once

using IfmLocalizationFactory = void* (__cdecl*)(const char*, int*);

// The host owns and initializes this provider. The return bits describe each
// AddFile result in call order; stock Init continues even if a file is missing.
inline unsigned LoadIfmToolLocalization(IfmLocalizationFactory factory) {
    static_assert(sizeof(void*) == 4, "Localize_001 offsets require the Win32 ABI");
    void* localize = factory ? factory("Localize_001", nullptr) : nullptr;
    if (!localize) {
        return 0;
    }

    // Editor Init 0x102cb030 loads boxrocket before calling base Init
    // 0x1098a890, which loads the remaining five files in order.
    static const char* const files[] = {
        "resource/boxrocket_%language%.txt",
        "resource/dmecontrols_%language%.txt",
        "resource/toolshared_%language%.txt",
        "Resource/vgui_%language%.txt",
        "Resource/platform_%language%.txt",
        "resource/boxrocket_%language%.txt",
    };
    using AddFile = bool (__thiscall*)(void*, const char*, const char*, bool);
    const auto addFile = reinterpret_cast<AddFile>((*static_cast<void***>(localize))[0x20 / sizeof(void*)]);
    unsigned loaded = 0;
    for (unsigned i = 0; i < sizeof(files) / sizeof(files[0]); ++i) {
        if (addFile(localize, files[i], nullptr, false)) {
            loaded |= 1u << i;
        }
    }
    return loaded;
}

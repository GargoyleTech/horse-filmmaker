#pragma once

#include <string_view>
#include "../sfm_dmxconvert/session_format.h"
#include "filesystem.h"
#include "tier2/fileutils.h"

// Uses the donor DataModel's bounded header size and GAME path resolution.
// Returns only an allowlist decision; RestoreFromFile must still parse the file.
inline bool IfmDatamodelHasSupportedHeader(const char* path) {
    if (!path || !*path || !g_pFullFileSystem) return false;
    char fullPath[MAX_PATH];
    if (!GenerateFullPath(path, "GAME", fullPath, sizeof(fullPath))) return false;
    const FileHandle_t file = g_pFullFileSystem->Open(fullPath, "rb", "GAME");
    if (file == FILESYSTEM_INVALID_HANDLE) return false;

    char bytes[DMX_MAX_HEADER_LENGTH];
    int used = 0;
    while (used < static_cast<int>(sizeof(bytes))) {
        const int remaining = static_cast<int>(sizeof(bytes)) - used;
        const int count = g_pFullFileSystem->Read(bytes + used, remaining, file);
        if (count <= 0 || count > remaining) break;
        used += count;
        // Both markers must be within the bounded prefix. A partial read may
        // split either marker; check the accumulated bytes after each read.
        const std::string_view prefix(bytes, static_cast<size_t>(used));
        const auto start = prefix.find("<!-- dmx");
        if (start != std::string_view::npos && prefix.find("-->", start + 8) != std::string_view::npos) break;
    }
    g_pFullFileSystem->Close(file);
    return sfm::IsSupportedSessionHeader(std::string_view(bytes, static_cast<size_t>(used)));
}

#include "session_upgrade.h"
#include "base/core_process.h"
#include "base/core_util.h"
#include "dmx.hpp"
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <regex>

namespace sfm_core {

static void moduleAnchor() {}

static std::wstring locateConverterExe() {
    HMODULE self = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&moduleAnchor), &self) && self) {
        wchar_t path[MAX_PATH * 2]{};
        const DWORD n = GetModuleFileNameW(self, path, MAX_PATH * 2);
        if (n > 0 && n < MAX_PATH * 2) {
            std::wstring dir(path, n);
            const size_t slash = dir.find_last_of(L"\\/");
            if (slash != std::wstring::npos) {
                dir.resize(slash + 1);
                return dir + L"sfm_session_convert.exe";
            }
        }
    }
    return {};
}

struct TempDirGuard {
    std::wstring dir;
    ~TempDirGuard() {
        if (dir.empty()) return;
        DeleteFileW((dir + L"\\source.dmx").c_str());
        DeleteFileW((dir + L"\\session.dmx").c_str());
        RemoveDirectoryW(dir.c_str());
    }
};

static std::wstring makeUpgradeTempDir(std::string &err) {
    wchar_t base[MAX_PATH * 2]{};
    const DWORD len = GetFullPathNameW(L"..", MAX_PATH * 2, base, nullptr);
    std::wstring parent;
    if (len > 0 && len < MAX_PATH * 2) {
        parent.assign(base, len);
    } else {
        wchar_t tmp[MAX_PATH * 2]{};
        const DWORD tlen = GetTempPathW(MAX_PATH * 2, tmp);
        if (!tlen || tlen >= MAX_PATH * 2) {
            err = "Cannot locate a temporary directory for session upgrade.";
            return {};
        }
        parent.assign(tmp, tlen);
    }
    while (!parent.empty() && (parent.back() == L'\\' || parent.back() == L'/')) parent.pop_back();
    static uint64_t seq = 0;
    for (int i = 0; i < 64; ++i) {
        wchar_t name[64]{};
        std::swprintf(name, 64, L"\\sfm-upgrade-%lu-%llu-%d", GetCurrentProcessId(),
                      static_cast<unsigned long long>(++seq), i);
        std::wstring candidate = parent + name;
        if (CreateDirectoryW(candidate.c_str(), nullptr)) {
            return candidate;
        }
    }
    err = "Cannot create a temporary directory for session upgrade.";
    return {};
}

std::string normalizeLevelName(std::string_view raw) {
    std::string name = normalizeSlashes(raw);
    if (endsWithIgnoreCase(name, ".bsp")) {
        name.resize(name.size() - 4);
        if (startsWithIgnoreCase(name, "maps/")) {
            name.erase(0, 5);
        }
    }
    return name;
}

std::string validateSessionBytes(const uint8_t *data, size_t size, std::string &outMap) {
    try {
        dmx::Document doc(dmx::Bytes(data, data + size));
        if (doc.header.find(" format sfm_session 20 -->") == dmx::View::npos) {
            return "Only binary 5, sfm_session 20 files are supported.";
        }
        const int film = doc[0].ref("activeClip");
        const auto &movie = doc[film];
        if (movie.type != "DmeFilmClip" || doc.num(movie.ref("timeFrame"), "duration") <= 0) {
            return "Missing movie or invalid duration.";
        }
        const auto mapName = movie.str("mapname");
        outMap = normalizeLevelName(std::string_view(mapName.data(), mapName.size()));
        const int group = movie.ref("subClipTrackGroup");
        if (group < 0) return {};
        bool hasFilm = false;
        for (int id : doc[group].refs("tracks")) {
            if (doc.num(id, "clipType") == 3) hasFilm = true;
        }
        if (!hasFilm) return "No film track found.";
    } catch (const std::exception &e) {
        return std::string("Cannot read the DMX session. ") + e.what();
    }
    return {};
}

std::string upgradeSessionBytes(std::vector<uint8_t> &bytes, bool &converted) {
    static constexpr std::string_view kCanonicalPrefix =
        "<!-- dmx encoding binary 5 format sfm_session 20 -->";
    if (bytes.size() >= kCanonicalPrefix.size() &&
        std::string_view(reinterpret_cast<const char *>(bytes.data()), kCanonicalPrefix.size()) == kCanonicalPrefix) {
        return {};
    }

    const size_t probeLen = std::min<size_t>(bytes.size(), 256);
    const std::string probe(reinterpret_cast<const char *>(bytes.data()), probeLen);
    static const std::regex kHeader(
        R"(^<!--\s+dmx\s+encoding\s+(binary|keyvalues2|keyvalues2_flat)\s+([0-9]+)\s+format\s+sfm_session\s+([0-9]+)\s+-->)");
    std::smatch match;
    if (!std::regex_search(probe, match, kHeader)) {
        return "Expected a binary or KeyValues2 SFM session.";
    }
    const std::string encKind = match[1].str();
    const int encoding = std::atoi(match[2].str().c_str());
    const int revision = std::atoi(match[3].str().c_str());
    if (revision < 1 || revision > 20) {
        return "Unsupported SFM session version " + match[3].str() + ".";
    }
    if (encKind == "binary" ? encoding > 5 : encoding != 1) {
        return "Unsupported DMX encoding " + encKind + " " + match[2].str() + ".";
    }

    const std::wstring worker = locateConverterExe();
    if (worker.empty()) {
        return "Cannot locate the x64 editor directory.";
    }
    if (GetFileAttributesW(worker.c_str()) == INVALID_FILE_ATTRIBUTES) {
        return "The x64 session converter is missing from bin.";
    }

    std::string err;
    TempDirGuard guard{makeUpgradeTempDir(err)};
    if (guard.dir.empty()) return err;

    const std::wstring sourcePath = guard.dir + L"\\source.dmx";
    const std::wstring resultPath = guard.dir + L"\\session.dmx";
    if (!writeAllBytesAtomic(sourcePath, bytes.data(), bytes.size(), true, &err)) {
        return "Cannot prepare a temporary session. " + err;
    }

    const ProcessResult proc = runProcess(worker, {L"source.dmx", L"session.dmx"}, guard.dir, true);
    if (!proc.started) {
        return "Could not run the x64 session converter. " + proc.error;
    }
    if (proc.exitCode != 0) {
        std::string stderrTrim = trimAscii(proc.stderrText);
        if (stderrTrim.size() > 500) stderrTrim.resize(500);
        return "Failed to upgrade session version " + std::to_string(revision) +
               " (exit " + std::to_string(proc.exitCode) + "). " + stderrTrim;
    }

    std::vector<uint8_t> upgraded;
    if (!readAllBytes(resultPath, upgraded, &err)) {
        return err;
    }
    std::string map;
    const std::string valErr = validateSessionBytes(upgraded.data(), upgraded.size(), map);
    if (!valErr.empty()) return valErr;

    bytes = std::move(upgraded);
    converted = true;
    return {};
}

} // namespace sfm_core
